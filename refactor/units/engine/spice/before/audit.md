# Audit: src/spice.h + src/spice.cpp

Score **22** (high 0 · medium 8 · low 6 · info 1) · classes: Spicer · public API documented 50% (7/14) · tests: tests/test_hcCoordTransform.cpp:22, tests/test_hcOrbit.cpp:15, tests/test_hcStarSystem.cpp:15, tests/test_hcTrajectory.cpp:19, tests/support/globals.cpp:23

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `mixed` · indent `mixed` · float alias `hcFloat` · errors `mixed (27 throw, 663 error returns)`

## Structure (1)
- **S01 medium** `src/spice.h:12` Spicer — rule of five incomplete: user-defined copy_assign/copy_ctor; missing dtor/move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).

## Memory (2)
- **M03 medium** `src/spice.cpp:292` spice.cpp — 5 call(s) to sprintf (L292, L293, L295, L296 … (+1)): std::format / std::ostringstream / snprintf.
- **M05 low** `src/spice.cpp:311` spice.cpp — 1 C-style cast(s) (L311): static_cast / narrowing made visible; a cast in numeric code often hides a type choice. *(verify)*

## Const-correctness (6)
- **C04 medium** `src/spice.cpp:8` spice.cpp — `#define FILE_SIZE 128`: an untyped macro — `inline constexpr <type> FILE_SIZE = 128;` (in a namespace, typed, scoped, debuggable).
- **C04 medium** `src/spice.cpp:9` spice.cpp — `#define WORD_SIZE 48`: an untyped macro — `inline constexpr <type> WORD_SIZE = 48;` (in a namespace, typed, scoped, debuggable).
- **C04 medium** `src/spice.cpp:10` spice.cpp — `#define MAXPTS 10`: an untyped macro — `inline constexpr <type> MAXPTS = 10;` (in a namespace, typed, scoped, debuggable).
- **C01 medium** `src/spice.h:26` Spicer — 2 member function(s) look const-correct but are not declared const (verify each): getPos (L26, body reads only), getHGCpos (L29, body reads only).
- **C02 low** `src/spice.h:35` Spicer — 3 class-type parameter(s) passed by value (transformFrame(const Vec3D posIn), transformFrame(const Vec<6, hcFloat> state), loadKernel(std::string filename)): `const T&` unless the function stores/moves it (verify: enums are fine by value).
- **C05 low** `src/spice.h:41` Spicer — 3 function(s) whose result is the point of calling them lack `[[nodiscard]]` (testfunc, checkError, loadKernel) — e.g. a dropped `bool` from an I/O function is a silent failure.

## Cleanup (3)
- **L04 low** `src/spice.cpp:26` spice.cpp — 18 write(s) to std streams outside dump/print functions (L26, L37, L100, L229, L319, L352 … (+12)): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L09 low** `src/spice.cpp:247` Spicer::testfunc — 143-line function.
- **L01 info** `src/spice.cpp:13` spice.cpp — `using namespace std` at file scope in a source file (acceptable; keep it out of headers).

## Documentation (3)
- **D01 medium** `src/spice.h:12` Spicer — class Spicer has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `src/spice.h:15` Spicer — 7/14 public members undocumented: Spicer (L15), Spicer (L16), operator= (L18), testfunc (L41), checkError (L43), initialize (L45), loadKernel (L47).
- **D04 low** `src/spice.h:1` spice.h — no `\file` block: without it Doxygen documents none of the file's free functions.

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
