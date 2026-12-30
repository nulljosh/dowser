# Dowser (ex-Mirage, ex-Arroyo)

Renamed 2026-12-30. Still on the old name on purpose: the Worker `mirage`, the bundle id `com.nulljosh.mirage`, the C files and their exports (`mirage_start` and friends), and the `mirage: ` event lines. mirage.jaybulb.com sends people on through `../redirects`.

The landing and web build for Dowser, the desert platformer in Joshua Tree. The game's source of truth is Joshua Tree's `user/mirage.c` and `mirage_core.h`; never copy them here.

**The source is only on joshuatree's local `arroyo` branch (checked 2026-12-30).** It was never merged to main or pushed. Build with `JT` pointing at an export of that branch: `git -C ../joshuatree archive arroyo user lib VERSION | tar x -C <dir>`. That rebuilds `landing/dowser.wasm` byte for byte. Its pre-push check refuses the branch (version 6.3.0 is behind main), so it needs bringing up to main first.

- `./build.sh` compiles them to `landing/dowser.wasm` with Homebrew LLVM, and copies `brand/tokens.css` and `icon.svg` into `landing/`. Commit the built wasm so a deploy needs no joshuatree checkout.
- `./deploy.sh` builds (needs `JT`), then `npx wrangler deploy` (Worker `mirage`, static assets from `landing/`, custom domain dowser.jaybulb.com). A push deploys nothing.
- The page runs the real game on a canvas directly under the tagline, with no frame around it. `landing/route.txt` is Duke's winning run (from `tools/checks/mirage-route.txt`); the page plays it until someone takes over. Sound and the finish time come from the event lines the game prints, so they need no change to the C. The game exports `mirage_start(w, h)`, `mirage_key(code, tick)` and `mirage_tick(tick)`; the page owns the loop at 100 ticks a second.
- Check a page change headless (Playwright in `../duke/scripts`), never in a browser on Joshua's screen.
- Design: `brand/BRAND.md` and `brand/tokens.css`. Paper, ink and terracotta, plus the game's sky and sand. Flat colours, the system font, no gradients, no teal or purple. Each room's band on the page is that room's own sky colour, so `landing/rooms/*.webp` must meet it with clean sky along the top edge.
