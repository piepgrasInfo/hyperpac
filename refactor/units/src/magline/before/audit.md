# Audit: src/magline.h + src/magline.cpp

Score **46** (high 1 · medium 11 · low 19 · info 1) · classes: Magline · public API documented 75% (21/28) · tests: tests/test_delaunayTriangulationSpherical.cpp:466, tests/test_delaunayTriangulationUtils.cpp:240, tests/test_instrument.cpp:12, tests/support/globals.cpp:22

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `nullptr` · indent `mixed` · float alias `hcFloat` · errors `mixed (30 throw, 703 error returns)`

## Structure (7)
- **S01 medium** `src/magline.h:20` Magline — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor (no move operations: every return/insert copies the owned buffers) — prefer the rule of zero (std::vector/unique_ptr members, then `= default` or nothing); otherwise declare all five.
- **S07 medium** `src/magline.h:42` Magline — two-phase initialisation (init(), initNULL(), clear()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S10 low** `src/magline.h:23` Magline — mutable static data (colorInvalid, colorClosed, colorPositive, colorNegative): global state that tests cannot isolate and that needs explicit init/clear calls. Prefer an instance passed in, a function-local static, or `static constexpr` for constants.
- **S08 low** `src/magline.h:28` Magline — 6 fundamental/pointer member(s) without default member initializer (numSamples, magdata, posdata, closed, valid, polarity): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S09 low** `src/magline.h:28` Magline — 6 public data member(s) (numSamples, magdata, posdata, closed, valid, polarity) next to 14 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S05 low** `src/magline.h:38` Magline — virtual destructor but no other virtual member and nothing derives from Magline in the project: the class is not polymorphic; drop `virtual` (keeps the type trivially destructible-friendly) or document the intended inheritance. *(verify)*
- **S04 low** `src/magline.h:40` Magline — copy assignment is hand-written over owning pointers: copy-and-swap (or value members) gives the strong exception guarantee for free.

## Memory (6)
- **M01 high** `src/magline.h:29` Magline — owning raw pointer member(s): magdata (Vec3D *), posdata (Vec3D *). Replace with std::vector / std::array / std::unique_ptr so copy, move and destruction are generated correctly.
- **M02 medium** `src/magline.cpp:79` magline.cpp — 9 `new` and 9 `delete` expression(s) (L79, L80, L625, L626, L627, L628 … (+12)): each is an ownership decision made by hand — std::vector / std::make_unique / std::array.
- **M05 medium** `src/magline.cpp:148` magline.cpp — 4 C-style cast(s) (L148, L354, L656, L661): static_cast / narrowing made visible; a cast in numeric code often hides a type choice. *(verify)*
- **M04 low** `src/magline.cpp:85` magline.cpp — 2 use(s) of NULL: `nullptr` (L85, L86).
- **M09 low** `src/magline.cpp:806` magline.cpp — 15 byte-reinterpreting cast(s) for binary I/O (L806, L807, L808, L809 … (+11)): static_assert(std::is_trivially_copyable_v<T>), document the on-disk format and endianness, and version it.
- **M08 low** `src/magline.h:55` Magline — 2 raw pointer parameter(s) in the public API (getAllValuesAtHeight(Vec3D *posData), getAllValuesAtHeight(Vec3D *magData)): document ownership and nullability, or use references / std::span / std::vector&.

## Const-correctness (4)
- **C04 medium** `src/magline.h:7` magline.h — `#define maxNumPointsPerMagline 1000`: an untyped macro — `inline constexpr <type> maxNumPointsPerMagline = 1000;` (in a namespace, typed, scoped, debuggable).
- **C04 medium** `src/magline.h:8` magline.h — `#define MAGLINE_NUM_POSITIONS 10`: an untyped macro — `inline constexpr <type> MAGLINE_NUM_POSITIONS = 10;` (in a namespace, typed, scoped, debuggable).
- **C01 medium** `src/magline.h:46` Magline — 6 member function(s) look const-correct but are not declared const (verify each): getMagVec (L46, body reads only), getPosVec (L49, body reads only), getValuesAtHeight (L52, body reads only), getAllValuesAtHeight (L55, body reads only), lowerDistLTupperDist (L62, body reads only), exportBinary (L68, body reads only).
- **C05 low** `src/magline.h:52` Magline — 5 function(s) whose result is the point of calling them lack `[[nodiscard]]` (getValuesAtHeight, lowerDistLTupperDist, isInSameFluxtubeAs, exportBinary, importBinary) — e.g. a dropped `bool` from an I/O function is a silent failure.

## Cleanup (12)
- **L13 medium** `src/magline.cpp:665` magline.cpp — exit() inside library code: return an error / throw so callers (and tests) can react (1, L665).
- **L03 low** `src/magline.cpp:12` magline.cpp — 1 C / quoted standard header include(s) (L12): `<cstdio>`, `<cmath>` … in angle brackets.
- **L04 low** `src/magline.cpp:37` magline.cpp — 21 write(s) to std streams outside dump/print functions (L37, L155, L176, L361, L410, L607 … (+15)): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L05 low** `src/magline.cpp:128` magline.cpp — commented-out code L128–L129: delete it (git remembers).
- **L05 low** `src/magline.cpp:131` magline.cpp — commented-out code L131–L132: delete it (git remembers).
- **L06 low** `src/magline.cpp:136` magline.cpp — marker: TODO. s.o.
- **L06 low** `src/magline.cpp:355` magline.cpp — marker: TODO s.u.
- **L06 low** `src/magline.cpp:368` magline.cpp — marker: TODO s.o.
- **L06 low** `src/magline.cpp:404` magline.cpp — marker: TODO: numerical accuracy per DEFINE ?
- **L09 low** `src/magline.cpp:587` Magline::createMaglineThroughPos — 145-line function.
- **L05 low** `src/magline.cpp:850` magline.cpp — commented-out code L850–L851: delete it (git remembers).
- **L01 info** `src/magline.cpp:14` magline.cpp — `using namespace std` at file scope in a source file (acceptable; keep it out of headers).

## Documentation (3)
- **D04 medium** `src/magline.h:1` magline.h — no `\file` block although the header declares 7 free function(s) (createMaglineOnTheFly, createMaglineOnTheFly_RK4, createMaglineOnTheFly_RK5, createMaglineOnTheFly_RKF45, createMaglineOnTheFly_RKF12): without it Doxygen documents none of the file's free functions.
- **D01 medium** `src/magline.h:20` Magline — class Magline has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `src/magline.h:23` Magline — 7/28 public members undocumented: colorInvalid (L23), colorClosed (L24), colorPositive (L25), colorNegative (L26), init (L42), initNULL (L43), clear (L44).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
