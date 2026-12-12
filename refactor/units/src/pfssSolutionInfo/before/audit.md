# Audit: src/pfssSolutionInfo.h + src/pfssSolutionInfo.cpp

Score **34** (high 0 · medium 9 · low 16 · info 2) · classes: PFSSsolutionInfo · public API documented 89% (25/28) · tests: tests/test_XuBorovskyCompare.cpp:16, tests/test_euv.cpp:203, tests/test_filenames.cpp:11, tests/test_footpointData.cpp:9, tests/test_probePI.cpp:4

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `mixed` · indent `mixed` · float alias `hcFloat` · errors `mixed (29 throw, 674 error returns)`

## Structure (10)
- **S01 medium** `src/pfssSolutionInfo.h:10` PFSSsolutionInfo — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S03 medium** `src/pfssSolutionInfo.h:43` PFSSsolutionInfo — operator== is a non-const member: cannot compare const objects; with C++20 consider `bool operator==(const PFSSsolutionInfo&) const = default;` / `auto operator<=>(...) const = default;`.
- **S03 medium** `src/pfssSolutionInfo.h:46` PFSSsolutionInfo — operator> is a non-const member: cannot compare const objects; with C++20 consider `bool operator==(const PFSSsolutionInfo&) const = default;` / `auto operator<=>(...) const = default;`.
- **S03 medium** `src/pfssSolutionInfo.h:49` PFSSsolutionInfo — operator< is a non-const member: cannot compare const objects; with C++20 consider `bool operator==(const PFSSsolutionInfo&) const = default;` / `auto operator<=>(...) const = default;`.
- **S07 medium** `src/pfssSolutionInfo.h:52` PFSSsolutionInfo — two-phase initialisation (initNULL(), clear(), init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S08 low** `src/pfssSolutionInfo.h:13` PFSSsolutionInfo — 9 fundamental/pointer member(s) without default member initializer (sizeofFloat, rss, ell, orderSHC, numR, numTheta, numPhi, computationTime …): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S09 low** `src/pfssSolutionInfo.h:13` PFSSsolutionInfo — 13 public data member(s) (sizeofFloat, model, method, group, rss, ell …) next to 7 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S04 low** `src/pfssSolutionInfo.h:30` PFSSsolutionInfo — copy constructor delegates to operator=: the assignment must then cope with an unconstructed object. Initialise members in the initializer list instead.
- **S01 low** `src/pfssSolutionInfo.h:37` PFSSsolutionInfo — empty user-provided destructor: it suppresses implicit move operations — `= default` or remove it.
- **S03 low** `src/pfssSolutionInfo.h:43` PFSSsolutionInfo — 3 hand-written comparison operators: C++20 `operator<=>` (defaulted, or one three-way function) replaces them.

## Memory (3)
- **M02 medium** `src/pfssSolutionInfo.cpp:186` pfssSolutionInfo.cpp — 1 `new` and 1 `delete` expression(s) (L186, L200): each is an ownership decision made by hand — std::vector / std::make_unique / std::array.
- **M05 low** `src/pfssSolutionInfo.cpp:63` pfssSolutionInfo.cpp — 3 C-style cast(s) (L63, L136, L147): static_cast / narrowing made visible; a cast in numeric code often hides a type choice. *(verify)*
- **M09 low** `src/pfssSolutionInfo.cpp:163` pfssSolutionInfo.cpp — 25 byte-reinterpreting cast(s) for binary I/O (L163, L165, L166, L167 … (+21)): static_assert(std::is_trivially_copyable_v<T>), document the on-disk format and endianness, and version it.

## Const-correctness (3)
- **C01 medium** `src/pfssSolutionInfo.h:43` PFSSsolutionInfo — 2 member function(s) look const-correct but are not declared const (verify each): operator== (L43, body reads only), operator> (L46, body reads only).
- **C02 low** `src/pfssSolutionInfo.h:33` PFSSsolutionInfo — 2 class-type parameter(s) passed by value (PFSSsolutionInfo(SynopticInfo synInf), init(SynopticInfo synInf)): `const T&` unless the function stores/moves it (verify: enums are fine by value).
- **C05 low** `src/pfssSolutionInfo.h:57` PFSSsolutionInfo — 3 function(s) whose result is the point of calling them lack `[[nodiscard]]` (exportBinary, importBinary, toString) — e.g. a dropped `bool` from an I/O function is a silent failure.

## Cleanup (7)
- **L10 low** `src/pfssSolutionInfo.cpp:38` PFSSsolutionInfo::PFSSsolutionInfo — 11 parameters: group them in a struct (options object).
- **L10 low** `src/pfssSolutionInfo.cpp:144` PFSSsolutionInfo::init — 11 parameters: group them in a struct (options object).
- **L08 low** `src/pfssSolutionInfo.h:8` pfssSolutionInfo.h — 1 typedef(s): `using X = ...;` (L8).
- **L10 low** `src/pfssSolutionInfo.h:33` PFSSsolutionInfo::PFSSsolutionInfo — 11 parameters: group them in a struct (options object).
- **L10 low** `src/pfssSolutionInfo.h:54` PFSSsolutionInfo::init — 11 parameters: group them in a struct (options object).
- **L01 info** `src/pfssSolutionInfo.cpp:11` pfssSolutionInfo.cpp — `using namespace std` at file scope in a source file (acceptable; keep it out of headers).
- **L01 info** `src/pfssSolutionInfo.cpp:13` pfssSolutionInfo.cpp — `using namespace boost` at file scope in a source file (acceptable; keep it out of headers).

## Documentation (4)
- **D01 medium** `src/pfssSolutionInfo.h:10` PFSSsolutionInfo — class PFSSsolutionInfo has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `src/pfssSolutionInfo.h:52` PFSSsolutionInfo — 3/28 public members undocumented: initNULL (L52), clear (L53), init (L54).
- **D04 low** `src/pfssSolutionInfo.h:1` pfssSolutionInfo.h — no `\file` block: without it Doxygen documents none of the file's free functions.
- **D05 low** `src/pfssSolutionInfo.h:10` PFSSsolutionInfo — identical brief on several members ('comparison operator' ×3): say what each one does differently.

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
