# Audit: engine/negotiator.h + engine/negotiator.cpp

Score **16** (high 0 · medium 4 · low 8 · info 1) · classes: glsl_type_set · public API documented 0% (0/2) · tests: tests/test_DMagline.cpp:12, tests/test_DPFSSsolution.cpp:14, tests/test_delaunayVertex.cpp:10, tests/test_hcCamera.cpp:14, tests/test_hcDFragment2D.cpp:19, tests/test_hcDFragment5D.cpp:16, tests/test_hcMenu.cpp:19, tests/test_hcProjection.cpp:15, tests/test_interpMagField.cpp:16, tests/test_negotiator.cpp:13, tests/test_overlay.cpp:16, tests/test_textureContainer.cpp:16, tests/test_visMagfield.cpp:15, tests/support/globals.cpp:7

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `nullptr` · indent `mixed` · float alias `hcFloat` · errors `mixed (30 throw, 725 error returns)`

## Memory (4)
- **M03 medium** `engine/negotiator.cpp:179` negotiator.cpp — 6 call(s) to malloc (L179, L180, L205, L206 … (+2)): std::vector / std::make_unique.
- **M03 medium** `engine/negotiator.cpp:304` negotiator.cpp — 4 call(s) to free (L304, L305, L306, L307): RAII owner instead.
- **M03 low** `engine/negotiator.cpp:113` negotiator.cpp — 1 call(s) to memset (L113): value-initialisation `T x{}` / std::fill.
- **M04 low** `engine/negotiator.cpp:117` negotiator.cpp — 1 use(s) of NULL: `nullptr` (L117).

## Cleanup (6)
- **L04 low** `engine/negotiator.cpp:129` negotiator.cpp — 4 write(s) to std streams outside dump/print functions (L129, L131, L138, L164): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L05 low** `engine/negotiator.cpp:388` negotiator.cpp — commented-out code L388–L389: delete it (git remembers).
- **L08 low** `engine/negotiator.h:28` negotiator.h — 1 typedef(s): `using X = ...;` (L28).
- **L07 low** `engine/negotiator.h:63` negotiator.h — unscoped enum: enumerators leak into the enclosing scope and convert to int silently; `enum class`.
- **L07 low** `engine/negotiator.h:70` negotiator.h — unscoped enum: enumerators leak into the enclosing scope and convert to int silently; `enum class`.
- **L01 info** `engine/negotiator.cpp:13` negotiator.cpp — `using namespace std` at file scope in a source file (acceptable; keep it out of headers).

## Documentation (3)
- **D04 medium** `engine/negotiator.h:1` negotiator.h — no `\file` block although the header declares 17 free function(s) (checkOGLError, parkerBackmapping, printAllUniforms, changeEndian, getInt): without it Doxygen documents none of the file's free functions.
- **D01 medium** `engine/negotiator.h:7` glsl_type_set — class glsl_type_set has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 low** `engine/negotiator.h:8` glsl_type_set — 2/2 public members undocumented: type (L8), name (L9).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
