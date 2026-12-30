OpenMorphyre 0.1.0 – HDR and fullscreen persistence

  START_SCENE=twin_stream bash run-rotation.sh
  CAMERA_SPEED=1.5 START_SCENE=fire_tubes bash run-rotation.sh
  CAMERA_SPEED=0.75 START_SCENE=true_raytrace bash run-rotation.sh

CAMERA_SPEED is a multiplier for the revised automatic camera routes.
Default 0.75, clamped to 0.25–3. Applies to the generic rotation player.
All names and previous N, V and arrow controls are unchanged.

Raytrace and True Raytrace alternate low flybys with overhead passes.
Cube Field keeps the R5 spline. Reflected Boid moves ahead along its
route toward the flock. MetaFlow follows the triangulated surface.
BioTunnel2 now looks inward from alongside the strands of the mesh.
Tex Tunnel passes both tangent vectors to the parallax shader.
Fire Tubes, Twin Stream, Cubic Tunnel and Tex Tunnel use individual
cruise speeds. BioTunnel2/3/Mix, Chained, Infectious and Simple Tunnel
also use continuous travel. Low bands add up to 32 percent to cruise.
Low frame rates can still cause judder. The VM limits elapsed time to
100 ms per frame and subdivides long travel steps at section boundaries.

  SDL_VIDEODRIVER=offscreen LIBGL_ALWAYS_SOFTWARE=1 bash test-flight.sh

This rebuilds and checks one scheme per affected scene with demo input.
No changes to local-r5. Keep the .vert and .frag files beside any-scene.
OpenMorphyre 0.0.36 – True Raytrace

  START_SCENE=true_raytrace bash run-rotation.sh

This new native OpenGL scene sits alongside the original R5 raytrace.
Use up/down for violet, aurora and solar, N for the name and V for
the 165 FPS cap. The rotation launcher still requires local-r5.
Keep TrueRay.vert and TrueRay.frag alongside the any-scene binary.

Standalone with the violet theme, no R5 files required:
  bash build-any.sh
  ./any-scene . true_raytrace --fullscreen

The playback monitor drives the central sphere and ring using the low
FFT bins (about 23 to 141 Hz). Satellite spheres also follow individual
bands. --demo uses a synthetic pulse in memory, without sound output.
The renderer traces mathematical spheres and a floor in a GLSL fragment
shader. It evaluates up to four surface hits per pixel, with secondary
reflection rays and analytic shadow tests. It uses no hardware RT API.
Cost scales with drawable resolution.

Headless smoke test for all three themes:
  SDL_VIDEODRIVER=offscreen LIBGL_ALWAYS_SOFTWARE=1 bash test-true-ray.sh
OpenMorphyre 0.0.35 – Raytrace

  START_SCENE=raytrace bash run-rotation.sh

Use up/down for the seven XML schemes, left/right for scenes, N for the
preset ID and V for the 165 FPS cap. Rotation starts on a random scheme.
For a direct start on purple after building, from tools/openmorphyre:

  ./any-scene ../../local-r5 raytrace --scheme raytrace_purpleballs

Use ./local-r5 instead if the assets are in this directory. Omitting
--scheme selects purple in the standalone raytrace player.

The original R5 script places 81 spheres over a chequered floor and draws
mirrored geometry, shadows and dual-paraboloid environment reflections.
This is the R5 Raytrace scene, with no hardware ray tracing requirement.
Its own script controls the camera. No extra beat animation is added.
Texture units 0 and 1 supply the reflection and lighting respectively.
Raytrace retains PNG alpha. grey() uses luminance, hue(-1) is interpreted
as a random hue rotation per texture load. R5 files remain unchanged.

  SDL_VIDEODRIVER=offscreen LIBGL_ALWAYS_SOFTWARE=1 bash test-raytrace.sh

This rebuilds the player and captures 36 demo frames per scheme, saving
the last frame and log for each inside captures. Requires local R5 assets.
OpenMorphyre 0.0.34.2 – flow background fix
Bind colormap and warp samplers to the second texture. Previously the
palette lookup sampled the flow field itself, producing bright debris.

By default, foreground scenes with BG_FLOW now use a black background
without flow edges. Their foreground and mask passes are still enabled.
BioTunnel2 keeps mapped flow to avoid black frames. Other background types
and the standalone background scene are preserved.
The original local-r5 files are not changed.

  START_SCENE=metamorph bash run-rotation.sh
  PUR3_FLOW=map bash run-rotation.sh

The second command enables mapped flow backgrounds with corrected texture
bindings. The 1.png;hue(-1); palette uses the base image without hue adjustment.
For the exact test preset after building, with local-r5 two levels up:
  ./any-scene ../../local-r5 metamorph --scheme metamorph_scheme37
OpenMorphyre 0.0.34.1
Press N to show or hide the current XML preset ID at the top center.
The white label uses a rounded black background with 75% opacity.
Without an XML preset the scene name is shown. The label starts hidden.
run-rotation.sh remembers the toggle across scenes and variants until exit.
The same shortcut also works in First Light independently of the H display.
OpenMorphyre 0.0.34 – metaballs (experimental)

Run from Skreensaver/tools/openmorphyre. Keep your local-r5 in the current
directory or two levels up, or set R5_ROOT to its absolute path.
  START_SCENE=metamorph bash run-rotation.sh
Left/right changes scene, up/down changes scheme. V toggles the 165 FPS cap.
Use --demo for synthetic input. run-first-light.sh is the legacy player.

For the pink preview variant with live input after building:
  ./any-scene "${R5_ROOT:-../../local-r5}" metamorph --scheme metamorph_scheme37
If local-r5 is in this directory, use ./local-r5 as the first argument.

Rotation now includes 31 scenes. The 12 new scenes use the 42 schemes in
meta-variants.tsv. ALL_VARIANTS=1 enables untested XML choices too.
visual-results.tsv controls rotation. Older scan reports are historical.
ZoomInside is omitted (empty frames, starfield only or opcode 83).

CVolume uses VM-backed signed fields, inverse-square balls and planar discs,
compact radial lookup, cube edge interpolation and gradient normals.
The kernel, scaling and opcode 117 (x+y*z) are inferred. Extra ball flags
are ignored. Appearance and timing may differ from R5. The preset itself
controls motion, audio mapping, materials and intentional triangle explosion.
Type 1 T2V3 trails are supported. Freed VM heap ranges can be reused.

Validation: 32 frames per listed scheme in SDL offscreen Mesa llvmpipe,
1280x720, demo input. GL readback and visual inspection of the last frame.
No live audio or NVIDIA performance validation. PUR3_META_TRACE=1 prints
generated vertex counts. Standalone geometry test:
  g++ -std=c++20 -O2 MetaballTest.cpp -o meta-test && ./meta-test
OpenMorphyre v0.0.19 | The Great Ones

Cube Spectrum | run from Skreensaver/tools/openmorphyre
  bash build-first-light.sh
  bash run-first-light.sh --spectrum --fullscreen --no-vsync
  bash run-first-light.sh --flat
  bash run-first-light.sh --thin
  bash run-first-light.sh --spectrum --backdrop /path/to/texture.jpg
  bash run-first-light.sh --spectrum --demo --frames 200 --snapshot

Requires the trusted local-r5/scenes/bin/cube_spectrum.pur3s (155232 bytes).
The 3 layouts use original Cube Spectrum VM code. This host selects 16
columns, 32 history rows, a 24 Hz history rate and a fixed cube model.
It loads data/cube_flat.t2n3v3 when available, otherwise builds a cube.
The custom lighting, camera zoom for Flat and backdrop are experimental.
Left/right cycle Oscilloscope, Tunnel, Cylinder, Flat, Thin. Modes pause
while inactive. Allow about 1.4 seconds to fill a new history.

Local-r5 tex/tunnel_rovastar2.jpg and tex/tunnel_rovastar3.jpg are optional.
The second filename is preferred for Flat. These are BgTexture references
in the XML schemes 101 and 102. They do not establish authorship.
The program uses a gently zoomed backdrop, not the full Warpdrive effect.
Neither original photos nor models nor scene files are included.
example/Cube-Spectrum.png shows cropped demo frames without those photos.

Live analysis uses 2048 samples, Hann window and 16 logarithmic bands.
Demo input is synthetic. Validation used Mesa offscreen and synthetic input.
Run the additional VM and FFT tests from this directory:
  g++ -O2 -std=c++20 SpectrumTest.cpp -o spectrum-test
  ./spectrum-test ../../local-r5/scenes/bin/cube_spectrum.pur3s
The scanner uses a cube-specific model and spectrum fixture. It does
not execute JavaScript. jsInt provides defaults and jsExec is a no-op.

Startup diagnostics are written to stderr. Fullscreen follows the first scene frame.
A missing monitor or disconnected audio stream selects DEMO mode.
Missing GLSL uses built-in shading unless a bump map requires GLSL.
Simple Tunnel
  bash tools/openmorphyre/run-first-light.sh --tunnel --fullscreen
  bash tools/openmorphyre/run-first-light.sh --tunnel --demo
  bash tools/openmorphyre/run-first-light.sh --tunnel --texture wall.jpg
  bash tools/openmorphyre/run-first-light.sh --tunnel --texture wall.png --bump normal.png

Use Left or Right to move through all five views.
Inactive scenes are paused. Keep the three scene files together in scenes/bin.
--switch-every N toggles every N frames for testing.
Expected local-r5/scenes/bin/simple_tunnel.pur3s SHA256
54f8541f1c39f8a42f8c0c34621b9a41a7230b9d8ddf09e8537eccbf18b88fbf

The default is a generated neon grid. PNG/JPEG decoding requires
gdk-pixbuf2. Paths are relative to the current directory. --bump needs
vParallax.glsl and fParallax.glsl in local-r5/shaders. Use a normal map
with RGB channels. Texture choices override the XML defaults manually.
The host maps peak audio level to speed and tint. The scene's six
sections are produced by its own step function. Depth shading and the
speed mapping are experimental. The frame rate is CPU loop throughput,
not a GPU completion measurement. No 4K performance claim.

Tests on Mesa llvmpipe with SDL offscreen and demo input:
2200 tunnel frames, 140 alternating frames, 15 frames with a test JPEG
and a PNG normal map, 15 frames with the fallback renderer.
Physical keyboard and live playback capture remain unverified here.

Scene scanner
  bash tools/openmorphyre/scan-scenes.sh > my-scenes.tsv
Optional first argument is the directory containing trusted .pur3s files.
This executes bytecode. Only use trusted files. The VM is not a sandbox.
compatibility.tsv lists all 99 files from the tested devkit. Opcodes and
external calls are static inventories before startup. The status shows
the first failure or completion of startup, init, step, render and kill
using synthetic host defaults, without GL. Seven completed this limited
probe. Completion does not imply usable graphics or player support.

Extract into Skreensaver/tools/openmorphyre. From the Skreensaver root:
  bash tools/openmorphyre/build-first-light.sh
  bash tools/openmorphyre/run-first-light.sh
  bash tools/openmorphyre/run-first-light.sh --demo

Dependencies: g++ with C++20, Linux x86-64, SDL2 runtime (including
SDL2 compatibility), desktop compatibility OpenGL, libEGL and libGL.
For audio: pactl and parec on the user session's PipeWire Pulse server.
Run as the desktop user. The launcher expects the trusted scene in
local-r5/scenes/bin/oscilloscope.pur3s. R5_ROOT can point elsewhere.
If local-r5/shaders/vSimple.glsl exists, the launcher compiles and uses
the selected scene programs from this directory. On an incomplete install
use FIRST_LIGHT_BUILTIN=1 bash tools/openmorphyre/run-first-light.sh
to use the built-in diagnostic palette instead. Local shaders still use
test colors, a generated environment map, and XML defaults. No original
assets or binaries are included. The player supports Oscilloscope, Simple Tunnel and Cube Spectrum.

F11 switches desktop fullscreen, Esc exits, H toggles the metrics HUD.
The window starts at 1280x720. Fullscreen follows the desktop's current
resolution and refresh rate. Frame time includes swap wait. The bottom
line of the HUD is the signal peak. No frame rate is guaranteed.
Options:
  --fullscreen       Start in desktop fullscreen
  --no-vsync         Request uncapped swap
  --no-hud           Hide the HUD
  --gain 2           Audio input multiplier, 0 < gain <= 100
  --source NAME.monitor  Override playback source (pactl list short sources)
  --demo             Generated input only, no audio server required
  --frames 200       Stop after 200 frames
  --snapshot         Write captures/<scene>.ppm on frame 3 or last
                     frame when --frames is set. Overwrites that path.

The default monitor is selected once at startup. Restart after changing
the output device. Audio is 48 kHz mono float PCM from parec, held in
memory only. Audio failure switches to DEMO with a warning. The player avoids
the microphone. The standalone player does not
write per-frame meshes. It is not integrated into the Skreensaver menu.

Test environment: SDL offscreen + Mesa llvmpipe. 200 frames with local
GLSL, 30 with built-in preview, 45 with a simulated pactl/parec pipe.
Live hardware capture, physical display keys and 4K/165 Hz unverified.
example/First-Light.png comes from the 100-frame --demo --no-hud test.

Regression harness (independent of the player)
Build: g++ -std=c++20 -O2 -Wall -Wextra Pur3VM.cpp -o pur3-test
Run: ./pur3-test path/to/oscilloscope.pur3s
Test scene SHA256 7e99318b7d4844c82cc53ddb5f325a6a9808ea5e8a705f480c4aae5b25472f8e
Use a separate working directory if you wish to keep old captures.
The test harness uses fixed word offsets for this specific build.

OP35 duplicates the top word. All 38 instances precede OP13 (load).
OP36 swaps the top two words. At word 1838, address, DUP, load,
SWAP and OP116 increment a pointer while preserving its prior value.
The routine at 1832 copies a zero-terminated string, including the zero.
Tests check both stack operations, underflow, empty and nonempty copies,
source integrity and destination boundaries.

OP114 adds an immediate word. At 23428 it computes index + 1.
Pointer access is checked on dereference. The experimental VM is not
a sandbox. Only run trusted scene files.
Word 1942 appends a decimal integer. Tests exercise OP101 subtraction,
OP102 multiplication, OP104 remainder and OP106 signed <= including
powers of ten. Arithmetic semantics outside tested cases remain tentative.

OP16 stores one word and preserves the destination. At word 23450
OP13 reads that address and OP17 sets the other field to the same -1.
Tests exercise this sequence, rejected operands and stack effects.
texLoad is diagnostic only. An empty path returns 0 by convention here,
a nonempty path gets a synthetic handle. No image is decoded.
XML uses defaults. No GPU shaders or vertex buffers are created.

44 PASS lines expected, including repeated geometry checks. Three complete
step calls run on the unmodified bytecode with deterministic synthetic
audio and experimental scalar settings (including a 1/165 time step).
The first frame uses the initial oscilloscope values, since the sample
filter runs after the scene has computed positions. Later frames must
change. The test checks 512 positions, 4088 N3V3 vertices, ribbon edges,
camera orthonormality and balanced stacks. The last capture overwrites
the earlier ones. example/oscilloscope.obj is the third frame.
Import as Wavefront OBJ in Blender. The XY strip can twist at its first
segment due to the initial last position. Normals are shader inputs.

OP64 is a dot product, OP111 bitwise AND. OP84 and OP85 implement
two- and four-point Vector3 interpolation. The uniform Catmull-Rom
coefficients are a working hypothesis. OP75 assumes a right-handed
OpenGL lookAt and column-major matrices. The camera test covers an
identity input and translated eye. setMatrix slots 0 and 1 are stored
separately. No reference renderer comparison has been performed.

Linux GL preview
  bash build-preview.sh
  ./pur3-preview path/to/oscilloscope.pur3s
Run from the tools directory or supply absolute paths. The preview
requires libEGL.so.1 and libGL.so.1 with desktop compatibility OpenGL
and framebuffer objects. EGL defaults to surfaceless. If unsupported,
try EGL_PLATFORM=x11 under an X11 or XWayland session. For Mesa software
rendering try LIBGL_ALWAYS_SOFTWARE=1. The non-GL test needs only C++20.

Both builds run init, step, step, render, step, render. The first draw
uses two targets and four draw calls. The second includes a fifth draw
sampling the previous mask. Old targets are released. OP33 can discard
a local and the remaining locals form a structured return in word 588.
OP20, OP22, OP25 and OP112 support channel packing and unpacking.

The GL build adds one readback check (45 PASS lines total) and writes
captures/oscilloscope.ppm at 1280x720 in the caller's working directory.
The PNG in example/ is a conversion of that output. No window is opened.
Experimental preview assumptions include -1 full size, -2 half size,
quad primitives, a fixed-function palette, custom additive blur and a
dark background. The VM uses original geometry and pass order. The
preview substitutes shading, ignores most GL state and does not compile
Morphyre shaders or load images. No live audio, real-time scheduling,
performance measurement, or Skreensaver integration. No original assets.

Generic player (experimental)
  bash build-any.sh
  ./any-scene ../../local-r5 knot_trail [--scheme ID] [--demo] [--frames N] [--snapshot]
  Scheme IDs: grep "<Scene id" ../../local-r5/scenes/SCENE.xml

0.0.39: HDR post-processing in any-scene / run-rotation.sh
RGBA16F main framebuffer, three bloom scales (half, quarter, eighth),
soft-knee extraction, separable Gaussian blur, ACES fitted tone mapping,
and smoothed bass modulation. Legacy scene intermediate buffers remain
RGBA8 for compatibility. Legacy First Light is unchanged.
Disable the entire post-process with --no-hdr. Environment settings:
BLOOM_INTENSITY=0.65 BLOOM_THRESHOLD=1.0 BLOOM_RADIUS=1.25
GLOW_AUDIO_STRENGTH=0.35 EXPOSURE=1.0
Example: BLOOM_INTENSITY=0.9 bash run-rotation.sh --fullscreen
CAMERA_SPEED_MULTIPLIER remains 0.75. No HDR monitor output is required.

0.1.0: Rotation preserves fullscreen state (including F11) across scene processes. Fullscreen windows are created directly in desktop fullscreen mode.
