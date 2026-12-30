<img src="icon.svg" width="80" height="80" alt="Dowser icon">

![version](https://img.shields.io/badge/version-v1.1.0-blue) ![license](https://img.shields.io/badge/license-MIT-green)

A small desert platformer about a girl, a borrowed walking stick and a town that is out of water. Formerly Mirage.

Named after dowsers, the people who walk dry ground with a stick and say where the water is.

The spring on the mesa has gone quiet and the town of Dry Creek is out of water. Wren takes Elder Pina's walking staff and climbs through a canyon, a cave and a salt flat to the Dust King, who is sitting on the spring.

**[dowser.jaybulb.com →](https://dowser.jaybulb.com)** Play it on the page.

<p>
<img src="docs/shots/town.png" width="400" alt="The town of Dry Creek">
<img src="docs/shots/canyon.png" width="400" alt="Red Canyon and a scorpion">
<img src="docs/shots/king.png" width="400" alt="The Dust King on the mesa">
<img src="docs/shots/spring.png" width="400" alt="The water back">
</p>

## Features

- Five rooms, one story, one sitting: Dry Creek, Red Canyon, the Cholla Caves, the Salt Flats and the Mesa.
- Our own pixel art, characters and story. Nothing borrowed.
- One C program, compiled to WebAssembly for the page. It plays itself up there until you take over, with sound and a clock to beat.
- Written as an app for Joshua Tree, the operating system I am building from scratch. It is not in a Joshua Tree release yet.
- Played to the end by Duke, the games autopilot. His winning run takes 37 seconds, and it is the one you see on the page.

## Where the code lives

The C lives in a Joshua Tree checkout, on the `arroyo` branch: `user/mirage_core.h` is the world and the story, `user/mirage.c` draws it (the files kept the old name). That branch is not on GitHub yet. This repo holds the landing, the built game and the native app. `JT=<that checkout> ./build.sh` compiles those files for the browser, and `npx wrangler deploy` ships the page.

## Play

| Key | |
|---|---|
| A and D, or the arrows | walk |
| W or Up | jump |
| Space | swing the staff |
| S, Down or Enter | talk, read a sign, turn the page |

On a phone the page shows a pad and two buttons instead.
