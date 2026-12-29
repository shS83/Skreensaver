OpenMorphyre v0.0.9 - experimental random and heap API
Build: g++ -std=c++20 -O2 -Wall -Wextra Pur3VM.cpp -o pur3-test
Run: ./pur3-test /path/to/oscilloscope.pur3s
Adds deterministic MT19937 rand() in [0,1), randint() inclusive bounds,
and malloc/free dispatch to checked VM heap. malloc argument is provisionally
interpreted as 32-bit words, not verified against original runtime. RNG sequence
and randint endpoint semantics are not verified against original runtime.
16 regression checks pass. Original init reaches PC 716 OP34, unsupported
cleanup convention (likely aggregate return); init is not complete. Geometry
capture remains unchanged from v0.0.8. No OpenGL rendering yet.
