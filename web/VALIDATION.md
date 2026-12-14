# Browser validation — 2026-12-14

Built from the original id Software release with Emscripten 3.1.74. The complete
`web/build.sh` pipeline passed, including original lcc/q3asm game-module builds,
demo installer checksum verification, extraction, and the WASM engine link.
Shell/Python syntax checks and `git diff --check` also passed.

Chromium checks:

- Click-to-start loads the original demo pak and GPL game modules.
- `q3dm1` loads; keyboard movement, firing, console text (including underscores),
  and local bot play work. Sarge was added and observed entering and fighting.
- `r_vertexLight` is 0 and normal lightmap mode `r_lightmap` is 0.
- Explicit lightmap-only mode was exercised separately.
- Base texture/lightmap multitexturing and original multipass shaders run.
- Sky cloud details render without the former diagonal triangle seam.
- Two stationary captures show cloud animation. In a 300×180 sky-only region,
  mean absolute RGB differences between captures were 27.44, 9.93, and 2.71.
- The final browser run reported zero WebGL console warnings/errors.
- A native ioquake3 OpenGL 1 build using the same demo data was used as a desktop
  rendering reference. No ioquake3 code was incorporated into this port. Camera
  and animation timing were not synchronized for a pixel-level comparison.

Local screenshot evidence is in `web/evidence/` (ignored by Git):

- `native-opengl-reference.jpg`
- `sky-clouds-frame-1.png` and `sky-clouds-frame-2.png`
- `animated-surfaces-fixed.png`
- `final-gameplay.png`
- Earlier failure and intermediate captures are retained for comparison.

The material/sky regression came from two compatibility issues: enum texture
modes sent through glTexEnvf were ignored by Emscripten, and the legacy shim
rewrote planar client-array pointers between shader passes. The adapter now
routes enum modes through glTexEnvi and restores original array descriptors
before each indexed draw. These were checked visually against the desktop
reference and through the captures above.

Limitations: this is a local-play prototype using Emscripten's legacy GL shim.
Other browsers, mobile controls, online multiplayer, and audio fidelity have
not been independently validated. Missing optional retail-era asset references
use fallbacks; demo assets themselves remain unchanged.
