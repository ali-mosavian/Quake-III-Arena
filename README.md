# Quake III Arena — original source browser port

This fork starts at id Software's original GPL source release, commit
`dbe4ddb10315479fc00086f08e25d968b4b43c49`, from
[id-Software/Quake-III-Arena](https://github.com/id-Software/Quake-III-Arena).
The unmodified release is on `original-source`; the browser port is on `wasm`.
It does not use ioquake3 engine code. GitHub may show ioquake3 as the fork-network
parent because GitHub groups these repositories into the same fork network.

The original C engine builds to WebAssembly, with SDL 1 and Emscripten's legacy
OpenGL emulation translating the original fixed-function renderer to WebGL 1.
Multitexturing combines base textures and baked BSP lightmaps. Original lcc and
q3asm tools compile the GPL game, cgame, and UI code to interpreted QVMs.

## Build and play

Requirements: CMake, Python 3, a host C compiler and Make, and Emscripten SDK
**3.1.74**. Install and activate that version using emsdk, then:

```sh
source /path/to/emsdk/emsdk_env.sh
./web/build.sh
python3 -m http.server 8003 --bind 127.0.0.1 --directory build-wasm
```

Open <http://127.0.0.1:8003> and click **Start demo**. It starts `q3dm1` and fills the local match with bots.
Click the canvas to capture the mouse. WASD moves, Space jumps, mouse or Ctrl fires,
Esc opens the menu/releases pointer lock, and ~ opens the console. Console commands
need a leading backslash, e.g. `\addbot sarge 2` or `\map q3dm7`.

The build script also finds an SDK at `../emsdk`, or at `$EMSDK`. Downloading demo
assets takes about 49 MB; no installer code is executed. `Q3_BUILD_JOBS` controls
parallel compiler jobs.

## Assets and licensing

Engine and game source are GPL-2.0-or-later; see [COPYING.txt](COPYING.txt) and the
original [README.txt](README.txt). The proprietary demo assets retain their own
license and are not committed to this repository.

`web/fetch_demo.py` downloads the unmodified Linux demo installer from the GWDG
mirror of id Software's FTP archive and verifies SHA-256
`64dee3f69b6e792d1da4fe0ac98fedc7eb1e37ea1027fb609a9fadd06150a4ec`.
It extracts the unchanged `demoq3/pak0.pk3` and accompanying EULA into `build-wasm`.
Read `build-wasm/DEMO-LICENSE.txt` before use or redistribution. The browser
launcher links it before starting. The separate `demoq3/pak1.pk3` contains only
QVMs built from the GPL sources in this checkout. No retail data or point-release
assets are required.

## Current scope

- Local play with bots, keyboard/mouse input, pointer lock, baked lightmaps, and SDL audio.
- 960×600 canvas; WebGL 1 using Emscripten compatibility shaders.
- UDP disabled. Online multiplayer needs a separate browser networking transport.
- Configuration lives in the in-memory filesystem and resets on reload.
- Demo data predates the GPL game code, so some optional sounds, medals, effects,
  and music references are missing and produce fallback messages.
- The compatibility renderer still has limits (including display-list surfaces
  and immediate-mode multitexture). It uses the original indexed array path.
- Browser validation has been performed in Chromium; other browsers and mobile
  controls have not been verified. Audio output needs a user gesture and has not
  been independently audited for fidelity.

Browser changes are in `web/`, the root CMake file, and small `__EMSCRIPTEN__`
platform guards in the original engine. The WebGL adapter restores client arrays before every shader pass, converts
32-bit indices to 16-bit, generates explicit texture names, translates desktop
texture formats, and routes texture environment enums through `glTexEnvi`.
These details are required for cloud layers and animated multipass materials.

Screenshot evidence is kept locally in
`web/evidence/` and excluded from Git along with generated binaries and game data.
