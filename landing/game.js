// The game on the page: Duke plays until someone takes over. Keys, touch, sound and the finish time.
const $ = id => document.getElementById(id), still = matchMedia("(prefers-reduced-motion: reduce)").matches;

(async () => {
  const canvas = $("screen"), box = $("game"), ctx = canvas.getContext("2d"), dec = new TextDecoder();
  const touch = matchMedia("(pointer: coarse)").matches;
  // 34 pixels of bar, then whole tiles both ways (20 by 11 at 48, or 18 by 16 on a phone), or the game leaves a black edge
  // and a phone gets a picture about its own size, so the words in the game stay readable
  let W, H, img, px;
  const size = () => {
    const wide = $("stage").clientWidth, side = touch && innerHeight < 500 && innerWidth > innerHeight, small = wide < 700 && !side;
    const tile = side ? Math.max(17, Math.floor((innerHeight - 50) / 11)) : small ? Math.max(17, Math.floor(wide / 18)) : 48;
    const w = tile * (small ? 18 : 20), h = 34 + tile * (small ? 16 : 11);
    box.style.maxWidth = side ? w + "px" : "";
    if (w === W && h === H) return false;
    W = canvas.width = w; H = canvas.height = h; img = ctx.createImageData(W, H); px = new Uint32Array(img.data.buffer);
    return true;
  };
  size();
  let mem, live = false, on = true, state = "", begun = 0;
  const { instance } = await WebAssembly.instantiateStreaming(fetch("dowser.wasm"), {
    jt: { syscall: (n, a, b, c) => { if (n !== 4) return -1; if (live) heard(dec.decode(new Uint8Array(mem.buffer, b, c)).trim()); return c; } }
  });
  const g = instance.exports; mem = g.memory;
  const fb = g.mirage_start(W, H);
  if (touch) g.mirage_touch();   // no keyboard hints in the game
  const blit = () => {   // 0x00RRGGBB in, RGBA out
    const src = new Uint32Array(mem.buffer, fb, W * H);
    for (let i = 0; i < src.length; i++) { const v = src[i]; px[i] = 0xff000000 | (v & 0xff) << 16 | (v & 0xff00) | (v >> 16 & 0xff); }
    ctx.putImageData(img, 0, 0);
  };
  blit();

  addEventListener("resize", () => { if (size()) { g.mirage_resize(W, H); blit(); } });   // the phone turned; the game goes on

  /* sound: the game prints what happens ("mirage: got key"); each line gets a few square-wave notes */
  let ac;
  const beep = (notes, len = .08, type = "square", vol = .05) => {
    if (!on || !ac) return;
    notes.forEach((f, i) => {
      const o = ac.createOscillator(), v = ac.createGain(), t = ac.currentTime + i * len;
      o.type = type; o.frequency.setValueAtTime(f, t); v.gain.setValueAtTime(vol, t); v.gain.exponentialRampToValueAtTime(.0001, t + len * 1.6);
      o.connect(v).connect(ac.destination); o.start(t); o.stop(t + len * 1.7);
    });
  };
  const SOUND = [["hurt", [196, 147]], ["fell", [220, 165, 110]], ["hit king", [130, 98]], ["hit", [330, 247]], ["got staff", [392, 494, 587, 784]], ["got key", [659, 784, 988, 1319]],
    ["gate open", [196, 262, 330, 392]], ["pear", [523, 659]], ["king wakes", [98, 92, 82]], ["king down", [392, 330, 262, 196, 131]], ["talk", [440]], ["read", [440]], ["room", [294, 392]],
    ["beaten", [523, 659, 784, 1047, 784, 1047]]];
  const clockText = ms => { const s = Math.round(ms / 1000); return Math.floor(s / 60) + ":" + String(s % 60).padStart(2, "0"); };
  function heard(line) {
    line = line.replace("mirage: ", "");
    if (line.startsWith("at ")) { state = line; return; }
    const s = SOUND.find(([k]) => line.startsWith(k)); if (s) beep(s[1], line === "beaten" ? .14 : .08);
    if (line === "again") { begun = vt; $("say").textContent = ""; }
    if (line === "beaten") {
      const ms = (vt - begun) * 10; let best = 0;
      try { best = +localStorage.getItem("best") || 0; if (!best || ms < best) localStorage.setItem("best", ms); } catch {}
      $("say").textContent = "Water back in " + clockText(ms) + (!best ? "." : ms < best ? ". Your best yet." : ". Best " + clockText(best) + ".");
    }
  }

  /* the clock: 100 ticks a second, ours, so it stops when the tab is hidden */
  let vt = 0, prev = performance.now(), owed = 0;
  // Duke's winning run, "d w 5 x16" a line: hold d and w, then five ticks, sixteen times. It plays until someone takes over.
  const K = { a: 97, d: 100, w: 119, s: 115, sp: 32, up: 256, down: 257, enter: 258, left: 261, right: 262 };
  const run = [];
  if (!still) try {
    for (const l of (await (await fetch("route.txt")).text()).split("\n")) {
      const k = l.split("#")[0].trim().split(/\s+/); if (!k[0]) continue;
      const rep = /^x\d+$/.test(k.at(-1)) ? +k.pop().slice(1) : 1, n = +k.pop();
      for (let i = 0; i < rep; i++) run.push([k.filter(x => x !== "-").map(x => K[x]), n]);
    }
  } catch {}
  let at = 0, left = 0, seen = true, rest = 0;
  new IntersectionObserver(e => { seen = e.at(-1).isIntersecting; }).observe(box);
  if (run.length) { g.mirage_key(1, 0); blit(); } else $("start").textContent = "Play";   // past the title card
  const loop = now => {
    owed = Math.min(owed + (now - prev) / 10, 10); prev = now;
    let drew = false;
    while (owed >= 1) {
      let d = Math.min(5, Math.floor(owed));
      if (!live) {
        if (!run.length || !seen) { owed = 0; break; }
        if (rest) { rest = Math.max(0, rest - d); if (!rest) { g.mirage_start(W, H); at = 0; } vt += d; owed -= d; continue; }
        if (!left) { if (at === run.length) { rest = 400; continue; } const [keys, n] = run[at++]; keys.forEach(k => g.mirage_key(k, vt)); left = n; drew = true; if (!left) continue; }
        d = Math.min(d, left); left -= d;
      }
      vt += d; owed -= d; if (g.mirage_tick(vt)) drew = true;
    }
    if (drew) blit();
    requestAnimationFrame(loop);
  };
  requestAnimationFrame(loop);

  const press = k => {
    if (!live) return;
    const talking = / talk 1/.test(state);
    if ((k === 119 || k === 256) && / ground 1/.test(state) && !talking) beep([262, 392], .05);
    if (k === 32 && / staff 1/.test(state) && !talking) beep([180], .06, "sawtooth", .04);
    g.mirage_key(k, vt); blit();
  };
  const takeOver = () => {
    if (!live) {
      live = true; box.classList.add("live"); state = "";
      try { ac = new (window.AudioContext || window.webkitAudioContext)(); } catch {}
      g.mirage_start(W, H); if (!run.length) g.mirage_key(1, vt); begun = vt; blit();
      if (touch) { $("say").textContent = "Down talks and turns the page."; $("stage").scrollIntoView({ block: "start", behavior: still ? "auto" : "smooth" }); }
    }
    box.focus({ preventScroll: true });
  };
  $("play").onclick = () => { takeOver(); if (!touch) box.scrollIntoView({ block: "center", behavior: still ? "auto" : "smooth" }); };
  $("start").onclick = takeOver;
  canvas.addEventListener("pointerdown", e => { if (live) { e.preventDefault(); box.focus({ preventScroll: true }); } });
  canvas.addEventListener("click", takeOver);
  $("snd").onclick = () => { on = !on; $("snd").textContent = on ? "Sound on" : "Sound off"; $("snd").setAttribute("aria-pressed", on); if (live) box.focus({ preventScroll: true }); };

  const CODES = { ArrowUp: 256, ArrowDown: 257, Enter: 258, ArrowLeft: 261, ArrowRight: 262 };
  const codeOf = e => CODES[e.key] || (e.key.length === 1 ? e.key.toLowerCase().charCodeAt(0) : 0);
  const WALK = [97, 100, 261, 262];   // A, D, Left, Right
  const held = new Set();   // walk keys down now, in the order they were pressed
  box.addEventListener("keydown", e => {
    if (!live && e.target === box && (e.key === "Enter" || e.key === " ")) { e.preventDefault(); takeOver(); return; }
    if (!live) return;
    if (e.metaKey) held.clear();   // a Mac sends no keyup for a key let go while Cmd is down
    const k = codeOf(e);
    if (!k || e.metaKey || e.ctrlKey || e.altKey) return;
    e.preventDefault();
    if (e.repeat) return;   // one press is one jump and one line of talk; holding a walk key is the timer's job
    if (WALK.includes(k)) { held.delete(k); held.add(k); }
    press(k);
  });
  const lift = k => { if (held.delete(k) && !held.size) g.mirage_release(); };   // no walk key down: stop now, do not slide
  box.addEventListener("keyup", e => lift(codeOf(e)));
  box.addEventListener("blur", () => [...held].forEach(lift));
  // keeps a held walk going through a jump or a swing: a press lasts 120 ms or more
  setInterval(() => { const walk = [...held].pop(); if (walk) press(walk); }, 50);
  // the touch pad: a held button repeats like a held key
  document.querySelectorAll(".pad button").forEach(b => {
    let t = 0;
    const k = +b.dataset.key, stop = () => { if (t) g.mirage_release(); clearInterval(t); t = 0; };
    b.addEventListener("pointerdown", e => { e.preventDefault(); if (!live) { takeOver(); return; } press(k); if (k === 97 || k === 100) { stop(); t = setInterval(() => press(k), 80); } });
    ["pointerup", "pointerleave", "pointercancel"].forEach(ev => b.addEventListener(ev, stop));
  });
})();
