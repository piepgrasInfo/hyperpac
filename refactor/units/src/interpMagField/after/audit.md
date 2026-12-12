# Audit: src/interpMagField.h + src/interpMagField.cpp

Score **35** (high 1 · medium 2 · low 26 · info 1) · classes: InterplanetaryMagField, TrackedMagline · public API documented 100% (71/71) · tests: tests/test_hcStarSystem.cpp:14, tests/test_interpMagField.cpp:11

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `nullptr` · indent `mixed` · float alias `hcFloat` · errors `mixed (30 throw, 719 error returns)`

## Structure (3)
- **S07 medium** `src/interpMagField.h:184` InterplanetaryMagField — two-phase initialisation (init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S09 low** `src/interpMagField.h:53` InterplanetaryMagField — 42 public data member(s) (overlay, sourceSurfaceIMG, photosphereIMG, sourceSurfaceIMG_fn, photosphereIMG_fn, labelTime …) next to 12 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S09 low** `src/interpMagField.h:220` TrackedMagline — 8 public data member(s) (magfield, solution, magline, invPos, photScribble, ssScribble …) next to 6 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*

## Memory (3)
- **M01 high** `src/interpMagField.h:222` TrackedMagline — owning raw pointer member(s): magline (Magline3D *), photScribble (hcScribbleDot *), ssScribble (hcScribbleDot *). Replace with std::vector / std::array / std::unique_ptr so copy, move and destruction are generated correctly.
- **M02 medium** `src/interpMagField.cpp:97` interpMagField.cpp — 0 `new` and 5 `delete` expression(s) (L97, L126, L131, L167, L168): each is an ownership decision made by hand — std::vector / std::make_unique / std::array.
- **M08 low** `src/interpMagField.h:137` InterplanetaryMagField — 2 raw pointer parameter(s) in the public API (control(GLFWwindow *window), screenshotCompilation(GLFWwindow *window)): document ownership and nullability, or use references / std::span / std::vector&.

## Const-correctness (3)
- **C02 low** `src/interpMagField.h:127` InterplanetaryMagField — 1 class-type parameter(s) passed by value (draw(GLuint programID)): `const T&` unless the function stores/moves it (verify: enums are fine by value).
- **C05 low** `src/interpMagField.h:172` InterplanetaryMagField — 1 function(s) whose result is the point of calling them lack `[[nodiscard]]` (initOverlay) — e.g. a dropped `bool` from an I/O function is a silent failure.
- **C05 low** `src/interpMagField.h:248` TrackedMagline — 2 function(s) whose result is the point of calling them lack `[[nodiscard]]` (appendToSolution, removeFromSolution) — e.g. a dropped `bool` from an I/O function is a silent failure.

## Cleanup (21)
- **L09 low** `src/interpMagField.cpp:231` InterplanetaryMagField::init — 159-line function.
- **L05 low** `src/interpMagField.cpp:262` interpMagField.cpp — commented-out code L262–L271: delete it (git remembers).
- **L05 low** `src/interpMagField.cpp:318` interpMagField.cpp — commented-out code L318–L319: delete it (git remembers).
- **L05 low** `src/interpMagField.cpp:367` interpMagField.cpp — commented-out code L367–L379: delete it (git remembers).
- **L05 low** `src/interpMagField.cpp:504` interpMagField.cpp — commented-out code L504–L513: delete it (git remembers).
- **L05 low** `src/interpMagField.cpp:516` interpMagField.cpp — commented-out code L516–L517: delete it (git remembers).
- **L09 low** `src/interpMagField.cpp:542` InterplanetaryMagField::updateOverlay — 184-line function.
- **L05 low** `src/interpMagField.cpp:577` interpMagField.cpp — commented-out code L577–L584: delete it (git remembers).
- **L05 low** `src/interpMagField.cpp:586` interpMagField.cpp — commented-out code L586–L591: delete it (git remembers).
- **L05 low** `src/interpMagField.cpp:934` interpMagField.cpp — commented-out code L934–L949: delete it (git remembers).
- **L05 low** `src/interpMagField.cpp:1034` interpMagField.cpp — commented-out code L1034–L1035: delete it (git remembers).
- **L09 low** `src/interpMagField.cpp:1043` InterplanetaryMagField::computeRotationsAndExit — 104-line function.
- **L05 low** `src/interpMagField.cpp:1055` interpMagField.cpp — commented-out code L1055–L1060: delete it (git remembers).
- **L05 low** `src/interpMagField.cpp:1099` interpMagField.cpp — commented-out code L1099–L1103: delete it (git remembers).
- **L05 low** `src/interpMagField.cpp:1105` interpMagField.cpp — commented-out code L1105–L1106: delete it (git remembers).
- **L05 low** `src/interpMagField.cpp:1129` interpMagField.cpp — commented-out code L1129–L1132: delete it (git remembers).
- **L05 low** `src/interpMagField.cpp:1136` interpMagField.cpp — commented-out code L1136–L1139: delete it (git remembers).
- **L05 low** `src/interpMagField.cpp:1159` interpMagField.cpp — commented-out code L1159–L1166: delete it (git remembers).
- **L05 low** `src/interpMagField.cpp:1168` interpMagField.cpp — commented-out code L1168–L1170: delete it (git remembers).
- **L05 low** `src/interpMagField.cpp:1201` interpMagField.cpp — commented-out code L1201–L1208: delete it (git remembers).
- **L01 info** `src/interpMagField.cpp:30` interpMagField.cpp — `using namespace std` at file scope in a source file (acceptable; keep it out of headers).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
