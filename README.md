# Hookshot (SDL2)

A 3D-tunnel paddle game in the style of the old Flash *Curveball*. Hit the ball back past the computer's paddle; move your paddle as you hit to bend the ball.
The physics (speeds, curve, AI skill, scoring, levels) are ported from the original game's ActionScript. The graphics are original.

- **Controls (handheld):** right stick moves the paddle, A/B/X/Y serves (cover the ball first), Select/Start quits.
- **Controls (PC):** mouse moves, click or Space serves, Esc quits.
- Single C file, SDL2 2D renderer, no other dependencies.

## Browser version

`web/index.html` is a single-file WebGL (three.js) version of the same game with the same physics. Open it in a browser (needs internet once, for three.js from a CDN), or host the `web/` folder on GitHub Pages. The **Classic graphics** button (or the G key) switches to a flat black-and-white wireframe look with blue and red paddles, like the original; the choice is remembered.

## Build

- **GitHub Actions:** every push builds a `Hookshot-tg5040` artifact (TrimUI Brick / Brick Pro, stock firmware). Download it from the Actions tab and copy the `Hookshot` folder to the SD card (check the app folder layout against an existing app).
- **PC:** `gcc -O2 hookshot.c -o hookshot $(sdl2-config --cflags --libs) -lm`
- **Own toolchain:** `./build.sh` (auto-detects the cross compiler and SDL2; `PC=1 ./build.sh` for a host build).

If the right stick doesn't respond, `launch.sh` logs button/axis numbers to `hookshot.log`; override the axes with `CB_RSX` / `CB_RSY`.

Status: not yet tested on a device.
