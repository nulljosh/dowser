# Dowser (ex-Mirage, ex-Arroyo)

Renamed 2026-12-30. Still on the old name on purpose: the Worker `mirage`, the bundle id `com.nulljosh.mirage`, the C files and their exports (`mirage_start` and friends), and the `mirage: ` event lines. mirage.jaybulb.com sends people on through `../redirects`.

The game, its landing and its app. The C is in `game/` and this repo is its home (moved here 2026-12-30; before that it existed only on joshuatree's local `arroyo` branch). `game/` keeps Joshua Tree's folder layout and file names so the game can go back into the OS. It is not in a Joshua Tree release, so never say it runs inside one.

- After a change to the C: `python3 game/tools/checks/mirage-core-check.py` plays the whole game and must pass. Sprites are drawn by `game/tools/gen/mirage_art.py` (needs Pillow), never by hand in `mirage_sprites.h`.
- The Apple Watch app (`app/watchos/`, inside the iPhone app) runs the same C. `mirage_wrist` and `mirage_tap` exist only under `MIRAGE_EMBED`, so the wasm is unchanged by them.
- `./build.sh` compiles them to `landing/dowser.wasm` with Homebrew LLVM, and copies `brand/tokens.css` and `icon.svg` into `landing/`. Commit the built wasm.
- `./deploy.sh` builds, then `npx wrangler deploy` (Worker `mirage`, static assets from `landing/`, custom domain dowser.jaybulb.com). A push deploys nothing.
- The page runs the real game on a canvas directly under the tagline, with no frame around it. `landing/route.txt` is Duke's winning run (from `tools/checks/mirage-route.txt`); the page plays it until someone takes over. Sound and the finish time come from the event lines the game prints, so they need no change to the C. The game exports `mirage_start(w, h)`, `mirage_key(code, tick)`, `mirage_release()` (the walk key came up) and `mirage_tick(tick)`; the page owns the loop at 100 ticks a second.
- Check a page change headless (Playwright in `../duke/scripts`), never in a browser on Joshua's screen.
- Design: `brand/BRAND.md` and `brand/tokens.css`. Paper, ink and terracotta, plus the game's sky and sand. Flat colours, the system font, no gradients, no teal or purple. Each room's band on the page is that room's own sky colour, so `landing/rooms/*.webp` must meet it with clean sky along the top edge.
