# Hookshot (SDL2)

A 3D-tunnel paddle game in the style of the old Flash *Curveball*. Hit the ball back past the computer's paddle; move your paddle as you hit to bend the ball.
The physics (field size 300x200, speeds, curve, AI skill, scoring, levels, hit corners) are ported from the original game's ActionScript. The graphics are original apart from the classic look, which imitates the original's colours and layout.

- **Controls (handheld):** right stick moves the paddle, A/B/X/Y serves (cover the ball first), Select/Start quits.
- **Controls (PC):** mouse moves, click or Space serves, Esc quits.
- Single C file, SDL2 2D renderer, no other dependencies.

## Browser version

`web/index.html` is a single-file WebGL (three.js) version of the same game with the same physics. Open it in a browser (needs internet once, for three.js from a CDN), or host the `web/` folder on GitHub Pages. The **Classic graphics** button (or G) switches to a flat green-wireframe look modelled on the original's screenshots. The modern look has an optional **3D camera** (C): off by default so the tunnel stays fixed like the classic one. Both remember your choice. The paddles are crossed into four corners, and the corner you hit lights up, as in the original.

## Build

- **GitHub Actions:** every push builds a `Hookshot-tg5040` artifact (TrimUI Brick / Brick Pro, stock firmware). Download it from the Actions tab and copy the `Hookshot` folder to the SD card (check the app folder layout against an existing app).
- **PC:** `gcc -O2 hookshot.c -o hookshot $(sdl2-config --cflags --libs) -lm`
- **Own toolchain:** `./build.sh` (auto-detects the cross compiler and SDL2; `PC=1 ./build.sh` for a host build).

The right stick is read as axes 3/4 (axes 2 and 5 are the L2/R2 triggers). If it still misbehaves, `launch.sh` logs button/axis numbers to `hookshot.log`; override the axes with `CB_RSX` / `CB_RSY`.

Status: not yet tested on a device.

## Handheld options

| Control | Action |
|---|---|
| L1 (button 4) | Switch Classic look (flat green wireframe, original colours and HUD) / modern look |
| R1 (button 5) | 3D camera on/off (modern look only; off by default so the tunnel stays fixed) |
| Keyboard G / C | Same, on a PC |

Choices are saved in `settings.txt`. If your Brick Pro reports different button numbers, run with `CB_DEBUG=1`, read `hookshot.log`, and set `CB_BTN_LOOK` / `CB_BTN_CAM` in `launch.sh`. Not yet tested on a real device.
