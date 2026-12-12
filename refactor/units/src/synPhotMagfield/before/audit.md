# Audit: src/synPhotMagfield.h + src/synPhotMagfield.cpp

Score **58** (high 0 · medium 13 · low 32 · info 1) · classes: SynopticInfo, SynPhotMagfield · public API documented 66% (30/45) · tests: tests/test_DPFSSsolution.cpp:65, tests/test_XuBorovskyCompare.cpp:460, tests/test_euv.cpp:201, tests/test_filenames.cpp:30, tests/test_footpointData.cpp:26, tests/test_pfss.cpp:111, tests/test_pfssSolution.cpp:376, tests/test_pfssSolutionInfo.cpp:39

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `nullptr` · indent `mixed` · float alias `hcFloat` · errors `mixed (30 throw, 706 error returns)`

## Structure (14)
- **S01 medium** `src/synPhotMagfield.h:16` SynopticInfo — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S03 medium** `src/synPhotMagfield.h:31` SynopticInfo — operator== is a non-const member: cannot compare const objects; with C++20 consider `bool operator==(const SynopticInfo&) const = default;` / `auto operator<=>(...) const = default;`.
- **S03 medium** `src/synPhotMagfield.h:33` SynopticInfo — operator> is a non-const member: cannot compare const objects; with C++20 consider `bool operator==(const SynopticInfo&) const = default;` / `auto operator<=>(...) const = default;`.
- **S03 medium** `src/synPhotMagfield.h:35` SynopticInfo — operator< is a non-const member: cannot compare const objects; with C++20 consider `bool operator==(const SynopticInfo&) const = default;` / `auto operator<=>(...) const = default;`.
- **S07 medium** `src/synPhotMagfield.h:41` SynopticInfo — two-phase initialisation (initNULL(), clear(), init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S01 medium** `src/synPhotMagfield.h:53` SynPhotMagfield — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S07 medium** `src/synPhotMagfield.h:64` SynPhotMagfield — two-phase initialisation (initNULL()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S09 low** `src/synPhotMagfield.h:19` SynopticInfo — 4 public data member(s) (instrument, dailyID, sinLatFormat, maxSinLat) next to 6 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S08 low** `src/synPhotMagfield.h:20` SynopticInfo — 3 fundamental/pointer member(s) without default member initializer (dailyID, sinLatFormat, maxSinLat): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S04 low** `src/synPhotMagfield.h:25` SynopticInfo — copy constructor delegates to operator=: the assignment must then cope with an unconstructed object. Initialise members in the initializer list instead.
- **S03 low** `src/synPhotMagfield.h:31` SynopticInfo — 3 hand-written comparison operators: C++20 `operator<=>` (defaulted, or one three-way function) replaces them.
- **S09 low** `src/synPhotMagfield.h:56` SynPhotMagfield — 1 public data member(s) (synInfo) next to 22 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S01 low** `src/synPhotMagfield.h:60` SynPhotMagfield — empty user-provided destructor: it suppresses implicit move operations — `= default` or remove it.
- **S06 low** `src/synPhotMagfield.h:66` SynPhotMagfield — 5 virtual function(s) in a derived class without `override` (load, save, addHomWhiteNoise, addPixelNoise, addSignedFractionNoise): verify which ones override a base member and mark them.

## Memory (7)
- **M02 medium** `src/synPhotMagfield.cpp:119` synPhotMagfield.cpp — 1 `new` and 1 `delete` expression(s) (L119, L125): each is an ownership decision made by hand — std::vector / std::make_unique / std::array.
- **M03 medium** `src/synPhotMagfield.cpp:350` synPhotMagfield.cpp — 7 call(s) to sprintf (L350, L914, L918, L922 … (+3)): std::format / std::ostringstream / snprintf.
- **M09 low** `src/synPhotMagfield.cpp:104` synPhotMagfield.cpp — 11 byte-reinterpreting cast(s) for binary I/O (L104, L106, L107, L108 … (+7)): static_assert(std::is_trivially_copyable_v<T>), document the on-disk format and endianness, and version it.
- **M07 low** `src/synPhotMagfield.cpp:215` synPhotMagfield.cpp — 5 fixed char buffer(s) (L215, L348, L796, L820 … (+1)): std::string / std::array<char, N>.
- **M03 low** `src/synPhotMagfield.cpp:226` synPhotMagfield.cpp — 3 call(s) to strncpy (L226, L821, L867): std::string.
- **M05 low** `src/synPhotMagfield.cpp:467` synPhotMagfield.cpp — 3 C-style cast(s) (L467, L597, L663): static_cast / narrowing made visible; a cast in numeric code often hides a type choice. *(verify)*
- **M04 low** `src/synPhotMagfield.cpp:720` synPhotMagfield.cpp — 1 use(s) of NULL: `nullptr` (L720).

## Const-correctness (3)
- **C01 medium** `src/synPhotMagfield.h:31` SynopticInfo — 1 member function(s) look const-correct but are not declared const (verify each): operator== (L31, body reads only).
- **C05 low** `src/synPhotMagfield.h:37` SynopticInfo — 2 function(s) whose result is the point of calling them lack `[[nodiscard]]` (exportBinary, importBinary) — e.g. a dropped `bool` from an I/O function is a silent failure.
- **C05 low** `src/synPhotMagfield.h:66` SynPhotMagfield — 15 function(s) whose result is the point of calling them lack `[[nodiscard]]` (load, openKPVT, openWSO, openWSOconverted, openSOHOMDI, openSOHOMDI_DAILY, openNSOGONG, openSDOHMI …) — e.g. a dropped `bool` from an I/O function is a silent failure.

## Cleanup (17)
- **L13 medium** `src/synPhotMagfield.cpp:187` synPhotMagfield.cpp — exit() inside library code: return an error / throw so callers (and tests) can react (3, L187, L196, L905).
- **L03 low** `src/synPhotMagfield.cpp:6` synPhotMagfield.cpp — 1 C / quoted standard header include(s) (L6): `<cstdio>`, `<cmath>` … in angle brackets.
- **L04 low** `src/synPhotMagfield.cpp:186` synPhotMagfield.cpp — 29 write(s) to std streams outside dump/print functions (L186, L195, L239, L308, L315, L322 … (+23)): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L06 low** `src/synPhotMagfield.cpp:330` synPhotMagfield.cpp — marker: TODO maxSinLat
- **L06 low** `src/synPhotMagfield.cpp:340` synPhotMagfield.cpp — marker: TODO: see readme ftp://vso.nso.edu/kpvt/synoptic/README
- **L06 low** `src/synPhotMagfield.cpp:511` synPhotMagfield.cpp — marker: TODO: put regex in filenames.cpp
- **L06 low** `src/synPhotMagfield.cpp:631` synPhotMagfield.cpp — marker: TODO
- **L06 low** `src/synPhotMagfield.cpp:676` synPhotMagfield.cpp — marker: TODO
- **L06 low** `src/synPhotMagfield.cpp:739` synPhotMagfield.cpp — marker: TODO: maxSinLat not employed
- **L06 low** `src/synPhotMagfield.cpp:740` synPhotMagfield.cpp — marker: TODO: maxSinLat not employed
- **L06 low** `src/synPhotMagfield.cpp:741` synPhotMagfield.cpp — marker: TODO: maxSinLat not employed
- **L06 low** `src/synPhotMagfield.cpp:742` synPhotMagfield.cpp — marker: TODO: maxSinLat not employed
- **L06 low** `src/synPhotMagfield.cpp:743` synPhotMagfield.cpp — marker: TODO: maxSinLat not employed
- **L06 low** `src/synPhotMagfield.cpp:744` synPhotMagfield.cpp — marker: TODO: maxSinLat not employed
- **L09 low** `src/synPhotMagfield.cpp:780` SynPhotMagfield::convertWSOtxtToWSOfits — 103-line function.
- **L08 low** `src/synPhotMagfield.h:10` synPhotMagfield.h — 1 typedef(s): `using X = ...;` (L10).
- **L01 info** `src/synPhotMagfield.cpp:18` synPhotMagfield.cpp — `using namespace std` at file scope in a source file (acceptable; keep it out of headers).

## Documentation (5)
- **D01 medium** `src/synPhotMagfield.h:26` SynopticInfo — 4/18 public members undocumented: SynopticInfo (L26), initNULL (L41), clear (L42), init (L43).
- **D01 medium** `src/synPhotMagfield.h:64` SynPhotMagfield — 11/27 public members undocumented: initNULL (L64), load (L66), openKPVT (L67), openWSO (L68), openWSOconverted (L69), openSOHOMDI (L70), openSOHOMDI_DAILY (L71), openNSOGONG (L72), openSDOHMI (L73), openVerDAILY (L74), openOwnFormat (L75).
- **D04 low** `src/synPhotMagfield.h:1` synPhotMagfield.h — no `\file` block: without it Doxygen documents none of the file's free functions.
- **D05 low** `src/synPhotMagfield.h:16` SynopticInfo — identical brief on several members ('comparison operator' ×3): say what each one does differently.
- **D05 low** `src/synPhotMagfield.h:19` SynopticInfo — 8 doc comment(s) without \brief while AUTOBRIEF is off in the Doxyfile: they render with an empty summary line (instrument, dailyID, sinLatFormat, maxSinLat, SynopticInfo, SynopticInfo).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
