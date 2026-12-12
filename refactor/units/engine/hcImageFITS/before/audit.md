# Audit: engine/hcImageFITS.h + engine/hcImageFITS.cpp

Score **32** (high 0 · medium 7 · low 18 · info 1) · classes: hcImageFITS · public API documented 53% (15/28) · tests: tests/support/globals.cpp:19

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `NULL` · indent `mixed` · float alias `hcFloat` · errors `mixed (21 throw, 582 error returns)`

## Structure (8)
- **S01 medium** `engine/hcImageFITS.h:21` hcImageFITS — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S02 medium** `engine/hcImageFITS.h:31` hcImageFITS — constructor `hcImageFITS(const std::string &filename)` is callable with one argument and not `explicit`: `hcImageFITS x = filename;` compiles silently.
- **S07 medium** `engine/hcImageFITS.h:36` hcImageFITS — two-phase initialisation (clear(), initNULL()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S10 low** `engine/hcImageFITS.h:24` hcImageFITS — mutable static data (mutexFits): global state that tests cannot isolate and that needs explicit init/clear calls. Prefer an instance passed in, a function-local static, or `static constexpr` for constants.
- **S09 low** `engine/hcImageFITS.h:25` hcImageFITS — 2 public data member(s) (filename, filePtr) next to 19 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S08 low** `engine/hcImageFITS.h:26` hcImageFITS — 1 fundamental/pointer member(s) without default member initializer (filePtr): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S04 low** `engine/hcImageFITS.h:29` hcImageFITS — copy constructor delegates to operator=: the assignment must then cope with an unconstructed object. Initialise members in the initializer list instead.
- **S06 low** `engine/hcImageFITS.h:39` hcImageFITS — 2 virtual function(s) in a derived class without `override` (load, save): verify which ones override a base member and mark them.

## Memory (5)
- **M02 medium** `engine/hcImageFITS.cpp:109` hcImageFITS.cpp — 12 `new` and 11 `delete` expression(s) (L109, L166, L229, L230, L257, L399 … (+17)): each is an ownership decision made by hand — std::vector / std::make_unique / std::array.
- **M04 low** `engine/hcImageFITS.cpp:68` hcImageFITS.cpp — 11 use(s) of NULL: `nullptr` (L68, L85, L193, L202 … (+7)).
- **M07 low** `engine/hcImageFITS.cpp:198` hcImageFITS.cpp — 2 fixed char buffer(s) (L198, L307): std::string / std::array<char, N>.
- **M05 low** `engine/hcImageFITS.cpp:573` hcImageFITS.cpp — 3 C-style cast(s) (L573, L576, L1014): static_cast / narrowing made visible; a cast in numeric code often hides a type choice. *(verify)*
- **M03 low** `engine/hcImageFITS.cpp:703` hcImageFITS.cpp — 2 call(s) to memcpy (L703, L712): std::copy / assignment (memcpy on non-trivial types is UB).

## Const-correctness (1)
- **C05 low** `engine/hcImageFITS.h:39` hcImageFITS — 11 function(s) whose result is the point of calling them lack `[[nodiscard]]` (load, save, dumpAllKeys, readKeyString, readKeyFloat, writeKeyFloat, writeKeyString, writeKeyComment …) — e.g. a dropped `bool` from an I/O function is a silent failure.

## Cleanup (9)
- **L13 medium** `engine/hcImageFITS.cpp:186` hcImageFITS.cpp — exit() inside library code: return an error / throw so callers (and tests) can react (3, L186, L893, L939).
- **L04 low** `engine/hcImageFITS.cpp:18` hcImageFITS.cpp — 23 write(s) to std streams outside dump/print functions (L18, L73, L123, L135, L146, L155 … (+17)): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L05 low** `engine/hcImageFITS.cpp:235` hcImageFITS.cpp — commented-out code L235–L236: delete it (git remembers).
- **L05 low** `engine/hcImageFITS.cpp:632` hcImageFITS.cpp — commented-out code L632–L633: delete it (git remembers).
- **L06 low** `engine/hcImageFITS.cpp:725` hcImageFITS.cpp — marker: TODO:	this implementation works like a box filter which seems to be quite bad for
- **L05 low** `engine/hcImageFITS.cpp:771` hcImageFITS.cpp — commented-out code L771–L772: delete it (git remembers).
- **L05 low** `engine/hcImageFITS.cpp:774` hcImageFITS.cpp — commented-out code L774–L775: delete it (git remembers).
- **L08 low** `engine/hcImageFITS.h:15` hcImageFITS.h — 1 typedef(s): `using X = ...;` (L15).
- **L01 info** `engine/hcImageFITS.cpp:12` hcImageFITS.cpp — `using namespace std` at file scope in a source file (acceptable; keep it out of headers).

## Documentation (3)
- **D04 medium** `engine/hcImageFITS.h:1` hcImageFITS.h — no `\file` block although the header declares 6 free function(s) (printerror, rescaleImage, rescaleSinLatGrid, getMean, getMean): without it Doxygen documents none of the file's free functions.
- **D01 medium** `engine/hcImageFITS.h:24` hcImageFITS — 13/28 public members undocumented: mutexFits (L24), clear (L36), initNULL (L37), writeKeyComment (L60), getHistogramMaximum (L63), getImageStatistics (L65), getPercentiles (L67), normalize (L69), rescale (L71), crosscor (L73), fft (L75), fft_inv (L77) ….
- **D05 low** `engine/hcImageFITS.h:25` hcImageFITS — 8 doc comment(s) without \brief while AUTOBRIEF is off in the Doxyfile: they render with an empty summary line (filename, filePtr, hcImageFITS, hcImageFITS, hcImageFITS, hcImageFITS).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
