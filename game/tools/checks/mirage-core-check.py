#!/usr/bin/env python3
"""Mirage's world, played on the host against the real code: user/mirage_core.h is compiled with the host's cc and

- the route in tools/checks/mirage-route.txt (a walk-through a person could type: talk to Pina, climb for the key, open the gate, beat the
  Dust King) is played from a fresh world and must end in "mirage: beaten" with every story beat on the way;
- without the staff a swing does nothing;
- walking into the first canyon pit without jumping costs a heart and puts Wren back where the room began.

`serve` runs the harness on stdin for Surf (games/mirage): "k CODE" presses a key (user/jtsys.h codes), "t N" runs N
steps and prints the state and mobs lines, "q" prints them now. Event lines ("mirage: got key") come as they happen.

`--final` plays the route and prints only the last state line (for tools/checks/ring3-mirage-check.py).

Usage: tools/checks/mirage-core-check.py [serve | --final]
"""
import os, subprocess, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from scratch import scratch_dir

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..")
HARNESS = r'''
#include <stdio.h>
#include <string.h>
#define AR_DATA
#define AR_SAY(s) fputs((s), stdout)
#include "mirage_core.h"
static void show(void) { char b[512]; ar_state(b); fputs(b, stdout); ar_mobs(b, sizeof b); fputs(b, stdout); fflush(stdout); }
int main(void) {
    char line[64];
    ar_reset();
    while (fgets(line, sizeof line, stdin)) {
        int v = 0;
        if (sscanf(line, "k %d", &v) == 1) ar_key(v);
        else if (sscanf(line, "t %d", &v) == 1) { while (v-- > 0) ar_step(); show(); }
        else if (line[0] == 'q') show();
        fflush(stdout);
    }
    return 0;
}
'''

# Keys as ar_key takes them. The route is tools/checks/mirage-route.txt.
KEYS = {"a": 97, "d": 100, "w": 119, "s": 115, "sp": 32, "up": 256, "down": 257, "enter": 258, "left": 261, "right": 262}
ROUTE = os.path.join(os.path.dirname(os.path.abspath(__file__)), "mirage-route.txt")


def route_ticks(path=ROUTE):
    """[(keys, steps)] one per tick, from the route file: "d w 5" is d and w then five steps, "d 5 x16" sixteen such"""
    out = []
    for line in open(path):
        tok = line.split("#")[0].split()
        if not tok: continue
        rep = int(tok.pop()[1:]) if tok[-1].startswith("x") else 1
        steps = int(tok.pop())
        keys = [k for k in tok if k != "-"]
        out += [(keys, steps)] * rep
    return out


def build():
    tmp = scratch_dir("miragecore")
    src, exe = os.path.join(tmp, "h.c"), os.path.join(tmp, "mirage-host")
    open(src, "w").write(HARNESS)
    subprocess.run(["cc", "-O1", "-Wall", "-Wextra", "-Werror", "-Wno-unused-function", "-I", os.path.join(ROOT, "user"), src, "-o", exe], check=True)
    return exe


def play(exe, lines):
    """Feeds harness lines, returns everything it printed."""
    return subprocess.run([exe], input="\n".join(lines) + "\n", capture_output=True, text=True, timeout=60).stdout


def route_lines(ticks):
    out = []
    for keys, steps in ticks: out += ["k %d" % KEYS[k] for k in keys] + ["t %d" % steps]
    return out


def main():
    exe = build()
    if sys.argv[1:] == ["serve"]:
        os.execv(exe, [exe])
    fails = []
    # the intro has two lines; then a swing with no staff, and a walk east with no jumping into the canyon's first pit
    out = play(exe, ["k 32", "k 32", "k 32", "t 30", "q"] + ["k 100", "t 5"] * 140)
    if "hit" in out or "staff 1" in out: fails.append("a swing without the staff hit something")
    if "mirage: room 1" not in out or "mirage: fell" not in out: fails.append("walking east never reached the canyon and fell in its pit")
    after = out.split("mirage: fell", 1)[-1].splitlines()   # the first fall (the walk goes on into the pit again)
    st = next((l.split() for l in after if l.startswith("mirage: at ")), [])
    if not st or st[2] != "1" or int(st[3]) > 12 or st[6] != "4": fails.append("after the fall Wren should be at the canyon's west edge with four hearts: " + " ".join(st))
    out = play(exe, route_lines(route_ticks()))
    if not out.strip(): fails.append("the route is empty")
    if "--final" in sys.argv:   # ring3-mirage-check.py compares the OS's last state line with this one
        print([l for l in out.splitlines() if l.startswith("mirage: at ")][-1]); return
    for beat in ("got staff", "room 1", "room 2", "got key", "room 3", "gate open", "room 4", "king wakes", "king down", "beaten"):
        if "mirage: " + beat not in out: fails.append("the route never reached \"%s\"" % beat)
    if fails:
        print("\n".join(out.strip().splitlines()[-12:]))
        for f in fails: print("FAIL:", f)
        sys.exit(1)
    print("PASS: Mirage played through on the host: staff, key, gate, the Dust King down and the water back")


if __name__ == "__main__":
    main()
