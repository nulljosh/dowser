// The footer: walk Wren along, the stick dips near water, dig.
const $ = id => document.getElementById(id), still = matchMedia("(prefers-reduced-motion: reduce)").matches;

(() => {
  const c = $("dig"), x = c.getContext("2d"), wren = new Image(), PX = 4, G = 43;   // G: the ground's top row
  let w = 0, me = 30, want = 30, face = 1, spring = 0, found = 0, holes = [], tries = 0, busy = false;
  const say = t => { $("digsay").textContent = t; };
  const hide = () => { do spring = 12 + Math.random() * (w - 24); while (Math.abs(spring - me) < Math.min(60, w / 4)); };
  const size = () => { const n = Math.ceil(c.clientWidth / PX); if (n === w) return; w = c.width = n; c.height = 55; holes = []; found = 0; me = want = Math.min(me, w - 12); hide(); wake(); };
  const box = (a, b, d, e, f) => { x.fillStyle = f; x.fillRect(Math.round(a), Math.round(b), Math.round(d), Math.round(e)); };
  const draw = () => {
    box(0, 0, w, 55, "#2b4a7a");
    x.fillStyle = "#33558a"; x.beginPath(); x.moveTo(w * .55, G); x.lineTo(w * .62, 14); x.lineTo(w * .8, 14); x.lineTo(w * .9, G); x.fill();
    for (let i = 0; i < w; i += 23) { box(i + 5, G - 3, 1, 3, "#5fa83e"); box(i + 7, G - 4, 1, 4, "#5fa83e"); }
    box(0, G, w, 12, "#7a2e22"); box(0, G, w, 1, "#a8432a");
    for (let i = 0; i < w; i += 17) box(i + (i % 3) * 4, G + 4 + i % 5, 2, 1, "#55201a");
    for (const h of holes) box(h - 4, G, 8, 4, "#38130e");
    if (found) {
      const n = Math.min(1, (found - 1) / 90), up = Math.min(18, found);
      box(spring - 1 - n * spring, G, n * w + 2, 3, "#3b7bc6");
      box(spring - 1, G - up, 3, up, "#7fc4f5");
      for (let i = 0; i < 6; i++) { const p = (found * 1.1 + i * 9) % 26, s = i % 2 ? 1 : -1; box(spring + s * p * .5, G - up - 4 + p * p / 22, 2, 2, "#bfe6f8"); }
    }
    const near = found ? 0 : Math.max(0, 1 - Math.abs(me - spring) / 45), step = me !== want && Math.floor(me / 4) % 2;
    x.save(); x.translate(Math.round(me), G - 16); if (face < 0) x.scale(-1, 1);
    if (wren.complete && wren.naturalWidth) x.drawImage(wren, step ? 16 : 0, 0, 16, 16, -8, 0, 16, 16);
    for (let i = 0; i < 12; i++) box(5 + i, 9 - 4 * (1 - near) * i / 11 + near * near * 6 * i / 11, 1, 2, "#e0ac66");   // up when dry, down when close
    x.restore();
  };
  const tick = () => {
    const d = want - me; if (Math.abs(d) > .8) { me += Math.sign(d) * Math.min(1.6, Math.abs(d)); face = Math.sign(d); } else me = want;
    if (found) found++;
    draw();
    busy = me !== want || (found > 0 && found < (still ? 2 : 900));
    if (busy) requestAnimationFrame(tick);
  };
  const wake = () => { if (!busy) { busy = true; requestAnimationFrame(tick); } };
  const go = v => { want = Math.max(10, Math.min(w - 10, v)); wake(); };
  const dig = () => {
    if (found) { found = 0; holes = []; tries = 0; hide(); say("It moved. Find it again."); wake(); return; }
    const off = Math.abs(me - spring); tries++;
    if (off < 9) { found = still ? 91 : 1; say(tries === 1 ? "There it is. First try." : "There it is. " + tries + " holes."); }
    else { holes.push(me); say(off < 26 ? "Damp. Very close." : off < 60 ? "Dry, but the stick moved." : "Dry as a bone."); }
    wake();
  };
  const place = e => (e.clientX - c.getBoundingClientRect().left) / PX;
  c.addEventListener("pointermove", e => { if (e.pointerType === "mouse" || e.buttons) go(place(e)); });
  c.addEventListener("click", e => { go(place(e)); const wait = () => me === want ? dig() : requestAnimationFrame(wait); wait(); });
  c.addEventListener("keydown", e => {
    if (e.key === "ArrowLeft") go(want - 6); else if (e.key === "ArrowRight") go(want + 6);
    else if (e.key === "Enter" || e.key === " ") dig(); else return;
    e.preventDefault();
  });
  wren.onload = wake; wren.src = "wren.png";
  new ResizeObserver(size).observe(c);
})();
