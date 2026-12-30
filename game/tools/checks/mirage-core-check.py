#!/usr/bin/env python3
"""Mirage's world, played on the host against the real code: user/mirage_core.h is compiled with the host's cc and

- the route in tools/checks/mirage-route.txt (a walk-through a person could type: talk to Pina, climb for the key, open the gate, beat the
  Dust King) is played from a fresh world and must end in "mirage: beaten" with every story beat on the way;
- without the staff a swing does nothing and Pina stops Wren from leaving town;
- walking into the canyon's first pit falls;
- jumping into the caves never sticks Wren in the wall;
- the Dust King cannot be knocked out of his room.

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
        else if (line[0] == 'g') {   /* g ROOM X Y: stand Wren there, staff in hand, nobody talking */
            int r, x, y;
            if (sscanf(line, "g %d %d %d", &r, &x, &y) == 3) { ar.talk = 0; ar.staff = 1; ar.room = r; ar.x = x * AR_FP; ar.y = y * AR_FP; ar.vx = ar.vy = ar.walk_t = 0; }
        }
        else if (line[0] == 'K') {   /* K X: the Dust King awake, standing at pixel X */
            int x;
            if (sscanf(line, "K %d", &x) == 1) for (int i = 0; i < ar.nmob; i++) if (ar.mob[i].kind == AR_KING_K) { ar.mob[i].x = x * AR_FP; ar.king_awake = 1; }
        }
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
    # with no staff a swing does nothing and the road east is closed: Pina calls her back
    out = play(exe, ["k 32"] * 3 + ["t 30", "q"] + ["k 100", "t 5"] * 140)
    if "hit" in out or "staff 1" in out: fails.append("a swing without the staff hit something")
    if "mirage: room 1" in out: fails.append("Wren left town without the staff")
    # a walk east with no jumping, into the canyon's first pit
    out = play(exe, ["g 1 -7 288"] + ["k 100", "t 5"] * 60)
    if "mirage: fell" not in out: fails.append("walking east never fell in the canyon's pit")
    # jumping into the caves: from anywhere near the canyon's edge she must come in through the mouth and keep walking, never stick in its wall
    for x in range(560, 632, 3):
        out = play(exe, ["g 1 %d 288" % x, "t 1", "k 100", "k 119"] + ["k 100", "t 5"] * 40)
        at = [l.split() for l in out.splitlines() if l.startswith("mirage: at ")][-1]
        if at[2] != "2" or int(at[3]) < 30: fails.append("jumping into the caves from x %d stuck: %s" % (x, " ".join(at)))
    # knocked toward the open west edge of his room, the Dust King stays in it (out of it the game could not be won)
    out = play(exe, ["g 4 70 288", "K -2", "k 97", "t 1"] + ["k 32", "t 20"] * 6)
    mobs = [l.split() for l in out.splitlines() if l.startswith("mirage: mobs")][-1]
    if "D" in mobs:
        x, y = int(mobs[mobs.index("D") + 1]), int(mobs[mobs.index("D") + 2])
        if x < 0 or y > 320: fails.append("the Dust King left his room: at %d,%d" % (x, y))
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
