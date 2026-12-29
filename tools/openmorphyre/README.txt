OpenMorphyre v0.0.16 - Oscilloscope render passes and optional EGL preview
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
