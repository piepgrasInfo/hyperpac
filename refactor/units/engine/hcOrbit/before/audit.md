# Audit: engine/hcOrbit.h + engine/hcOrbit.cpp

Score **35** (high 1 · medium 8 · low 14 · info 0) · classes: hcOrbit, hcObliquity · public API documented 45% (18/40) · tests: none

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `mixed` · indent `mixed` · float alias `hcFloat` · errors `mixed (24 throw, 628 error returns)`

## Structure (12)
- **S01 medium** `engine/hcOrbit.h:16` hcOrbit — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S07 medium** `engine/hcOrbit.h:44` hcOrbit — two-phase initialisation (initNULL()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S01 medium** `engine/hcOrbit.h:62` hcObliquity — rule of five incomplete: user-defined copy_assign/copy_ctor; missing dtor/move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S07 medium** `engine/hcOrbit.h:77` hcObliquity — two-phase initialisation (initNULL()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S09 low** `engine/hcOrbit.h:19` hcOrbit — 13 public data member(s) (epoch, sma0, ecc0, inc0, mlong0, w0 …) next to 8 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S08 low** `engine/hcOrbit.h:21` hcOrbit — 12 fundamental/pointer member(s) without default member initializer (sma0, ecc0, inc0, mlong0, w0, asc0, d_sma, d_ecc …): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S04 low** `engine/hcOrbit.h:36` hcOrbit — copy constructor delegates to operator=: the assignment must then cope with an unconstructed object. Initialise members in the initializer list instead.
- **S05 low** `engine/hcOrbit.h:40` hcOrbit — virtual destructor but no other virtual member and nothing derives from hcOrbit in the project: the class is not polymorphic; drop `virtual` (keeps the type trivially destructible-friendly) or document the intended inheritance. *(verify)*
- **S01 low** `engine/hcOrbit.h:40` hcOrbit — empty user-provided destructor: it suppresses implicit move operations — `= default` or remove it.
- **S08 low** `engine/hcOrbit.h:65` hcObliquity — 4 fundamental/pointer member(s) without default member initializer (angle, rasc, decl, phi0): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S09 low** `engine/hcOrbit.h:65` hcObliquity — 5 public data member(s) (angle, rasc, decl, phi0, rotperiod) next to 5 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S04 low** `engine/hcOrbit.h:72` hcObliquity — copy constructor delegates to operator=: the assignment must then cope with an unconstructed object. Initialise members in the initializer list instead.

## Memory (1)
- **M05 low** `engine/hcOrbit.cpp:231` hcOrbit.cpp — 3 C-style cast(s) (L231, L238, L239): static_cast / narrowing made visible; a cast in numeric code often hides a type choice. *(verify)*

## Const-correctness (3)
- **C01 medium** `engine/hcOrbit.h:46` hcOrbit — 6 member function(s) look const-correct but are not declared const (verify each): getSemiMajorAxis (L46, body reads only), getSemiMajorAxis (L47, body reads only), getOrbitalPeriod (L48, body reads only), evaluateAt (L49, body reads only), evaluateAt (L50, body reads only), dump (L55, body reads only).
- **C01 medium** `engine/hcOrbit.h:79` hcObliquity — 2 member function(s) look const-correct but are not declared const (verify each): getCartRotAxis (L79, body reads only), dump (L83, body reads only).
- **C05 low** `engine/hcOrbit.h:80` hcObliquity — 2 function(s) whose result is the point of calling them lack `[[nodiscard]]` (getRotState, getOrientation) — e.g. a dropped `bool` from an I/O function is a silent failure.

## Cleanup (3)
- **L10 low** `engine/hcOrbit.cpp:27` hcOrbit::hcOrbit — 13 parameters: group them in a struct (options object).
- **L10 low** `engine/hcOrbit.h:37` hcOrbit::hcOrbit — 13 parameters: group them in a struct (options object).
- **L06 low** `engine/hcOrbit.h:69` hcOrbit.h — marker: TODO: make this seconds

## Documentation (3)
- **D01 medium** `engine/hcOrbit.h:29` hcOrbit — 18/26 public members undocumented: d_ecc (L29), d_inc (L30), d_mlong (L31), d_w (L32), d_asc (L33), hcOrbit (L35), hcOrbit (L36), hcOrbit (L37), ~hcOrbit (L40), operator= (L42), initNULL (L44), getSemiMajorAxis (L46) ….
- **D01 medium** `engine/hcOrbit.h:73` hcObliquity — 4/14 public members undocumented: hcObliquity (L73), operator= (L75), initNULL (L77), dump (L83).
- **D04 low** `engine/hcOrbit.h:1` hcOrbit.h — no `\file` block: without it Doxygen documents none of the file's free functions.

## Tests (1)
- **T01 high** `engine/hcOrbit.h:1` hcOrbit, hcObliquity — no test file references hcOrbit, hcObliquity (project test framework: gtest; installed: gtest, gtest_main, boost).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
