# Audit: src/instrumentsACE.h + src/instrumentsACE.cpp

Score **93** (high 1 · medium 26 · low 36 · info 1) · classes: ObsACE_SWEPAM_full, ObsACE_SWESWI, ObsACE_MAG_4min, InstACE_SWEPAM_full, InstACE_SWESWI, InstACE_MAG_4min · public API documented 38% (29/75) · tests: none

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `mixed` · indent `mixed` · float alias `hcFloat` · errors `mixed (29 throw, 673 error returns)`

## Structure (34)
- **S01 medium** `src/instrumentsACE.h:17` ObsACE_SWEPAM_full — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S02 medium** `src/instrumentsACE.h:29` ObsACE_SWEPAM_full — constructor `ObsACE_SWEPAM_full(std::string line="")` is callable with one argument and not `explicit`: `ObsACE_SWEPAM_full x = line;` compiles silently.
- **S01 medium** `src/instrumentsACE.h:52` ObsACE_SWESWI — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S02 medium** `src/instrumentsACE.h:68` ObsACE_SWESWI — constructor `ObsACE_SWESWI(std::string line="")` is callable with one argument and not `explicit`: `ObsACE_SWESWI x = line;` compiles silently.
- **S01 medium** `src/instrumentsACE.h:93` ObsACE_MAG_4min — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S02 medium** `src/instrumentsACE.h:96` ObsACE_MAG_4min — constructor `ObsACE_MAG_4min(std::string line="", Vec3D posSC_HAE=Vec3D(0.0,0.0,0.0))` is callable with one argument and not `explicit`: `ObsACE_MAG_4min x = line;` compiles silently.
- **S01 medium** `src/instrumentsACE.h:126` InstACE_SWEPAM_full — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S02 medium** `src/instrumentsACE.h:129` InstACE_SWEPAM_full — constructor `InstACE_SWEPAM_full(const std::string &directory="", hcSpacecraft *spacecraft=NULL)` is callable with one argument and not `explicit`: `InstACE_SWEPAM_full x = directory;` compiles silently.
- **S01 medium** `src/instrumentsACE.h:146` InstACE_SWESWI — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S02 medium** `src/instrumentsACE.h:149` InstACE_SWESWI — constructor `InstACE_SWESWI(const std::string &directory="", hcSpacecraft *spacecraft=NULL)` is callable with one argument and not `explicit`: `InstACE_SWESWI x = directory;` compiles silently.
- **S01 medium** `src/instrumentsACE.h:166` InstACE_MAG_4min — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S02 medium** `src/instrumentsACE.h:169` InstACE_MAG_4min — constructor `InstACE_MAG_4min(const std::string &directory="", hcSpacecraft *spacecraft=NULL)` is callable with one argument and not `explicit`: `InstACE_MAG_4min x = directory;` compiles silently.
- **S08 low** `src/instrumentsACE.h:20` ObsACE_SWEPAM_full — 3 fundamental/pointer member(s) without default member initializer (speedProt, ACEepoch, ratioHE4toProt): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S09 low** `src/instrumentsACE.h:20` ObsACE_SWEPAM_full — 8 public data member(s) (speedProt, ACEepoch, ratioHE4toProt, velProton_GSM, velProton_GSE, velProton_RTN …) next to 5 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S04 low** `src/instrumentsACE.h:30` ObsACE_SWEPAM_full — copy constructor delegates to operator=: the assignment must then cope with an unconstructed object. Initialise members in the initializer list instead.
- **S01 low** `src/instrumentsACE.h:31` ObsACE_SWEPAM_full — empty user-provided destructor: it suppresses implicit move operations — `= default` or remove it.
- **S06 low** `src/instrumentsACE.h:37` ObsACE_SWEPAM_full — 2 virtual function(s) in a derived class without `override` (operator/=, importBinary): verify which ones override a base member and mark them.
- **S08 low** `src/instrumentsACE.h:55` ObsACE_SWESWI — 6 fundamental/pointer member(s) without default member initializer (speedProt, ACEepoch, ratioHE4toProt, n64, swicsflag, qualflag): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S09 low** `src/instrumentsACE.h:55` ObsACE_SWESWI — 11 public data member(s) (speedProt, ACEepoch, ratioHE4toProt, velProton_GSM, velProton_GSE, velProton_RTN …) next to 6 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S04 low** `src/instrumentsACE.h:69` ObsACE_SWESWI — copy constructor delegates to operator=: the assignment must then cope with an unconstructed object. Initialise members in the initializer list instead.
- **S01 low** `src/instrumentsACE.h:70` ObsACE_SWESWI — empty user-provided destructor: it suppresses implicit move operations — `= default` or remove it.
- **S06 low** `src/instrumentsACE.h:76` ObsACE_SWESWI — 2 virtual function(s) in a derived class without `override` (operator/=, importBinary): verify which ones override a base member and mark them.
- **S04 low** `src/instrumentsACE.h:97` ObsACE_MAG_4min — copy constructor delegates to operator=: the assignment must then cope with an unconstructed object. Initialise members in the initializer list instead.
- **S01 low** `src/instrumentsACE.h:98` ObsACE_MAG_4min — empty user-provided destructor: it suppresses implicit move operations — `= default` or remove it.
- **S06 low** `src/instrumentsACE.h:104` ObsACE_MAG_4min — 2 virtual function(s) in a derived class without `override` (operator/=, importBinary): verify which ones override a base member and mark them.
- **S04 low** `src/instrumentsACE.h:130` InstACE_SWEPAM_full — copy constructor delegates to operator=: the assignment must then cope with an unconstructed object. Initialise members in the initializer list instead.
- **S01 low** `src/instrumentsACE.h:131` InstACE_SWEPAM_full — empty user-provided destructor: it suppresses implicit move operations — `= default` or remove it.
- **S06 low** `src/instrumentsACE.h:138` InstACE_SWEPAM_full — 1 virtual function(s) in a derived class without `override` (loadObservationsVirtual): verify which ones override a base member and mark them.
- **S04 low** `src/instrumentsACE.h:150` InstACE_SWESWI — copy constructor delegates to operator=: the assignment must then cope with an unconstructed object. Initialise members in the initializer list instead.
- **S01 low** `src/instrumentsACE.h:151` InstACE_SWESWI — empty user-provided destructor: it suppresses implicit move operations — `= default` or remove it.
- **S06 low** `src/instrumentsACE.h:158` InstACE_SWESWI — 1 virtual function(s) in a derived class without `override` (loadObservationsVirtual): verify which ones override a base member and mark them.
- **S04 low** `src/instrumentsACE.h:170` InstACE_MAG_4min — copy constructor delegates to operator=: the assignment must then cope with an unconstructed object. Initialise members in the initializer list instead.
- **S01 low** `src/instrumentsACE.h:171` InstACE_MAG_4min — empty user-provided destructor: it suppresses implicit move operations — `= default` or remove it.
- **S06 low** `src/instrumentsACE.h:175` InstACE_MAG_4min — 1 virtual function(s) in a derived class without `override` (loadObservationsVirtual): verify which ones override a base member and mark them.

## Memory (5)
- **M05 medium** `src/instrumentsACE.cpp:61` instrumentsACE.cpp — 19 C-style cast(s) (L61, L62, L63, L64 … (+15)): static_cast / narrowing made visible; a cast in numeric code often hides a type choice. *(verify)*
- **M02 medium** `src/instrumentsACE.cpp:156` instrumentsACE.cpp — 6 `new` and 0 `delete` expression(s) (L156, L375, L526, L627, L739, L849): each is an ownership decision made by hand — std::vector / std::make_unique / std::array.
- **M09 low** `src/instrumentsACE.cpp:170` instrumentsACE.cpp — 18 byte-reinterpreting cast(s) for binary I/O (L170, L171, L172, L192 … (+14)): static_assert(std::is_trivially_copyable_v<T>), document the on-disk format and endianness, and version it.
- **M04 low** `src/instrumentsACE.cpp:646` instrumentsACE.cpp — 2 use(s) of NULL: `nullptr` (L646, L757).
- **M04 low** `src/instrumentsACE.h:129` instrumentsACE.h — 3 use(s) of NULL: `nullptr` (L129, L149, L169).

## Const-correctness (8)
- **C02 low** `src/instrumentsACE.h:29` ObsACE_SWEPAM_full — 1 class-type parameter(s) passed by value (ObsACE_SWEPAM_full(std::string line)): `const T&` unless the function stores/moves it (verify: enums are fine by value).
- **C05 low** `src/instrumentsACE.h:40` ObsACE_SWEPAM_full — 3 function(s) whose result is the point of calling them lack `[[nodiscard]]` (clone, exportBinary, importBinary) — e.g. a dropped `bool` from an I/O function is a silent failure.
- **C02 low** `src/instrumentsACE.h:68` ObsACE_SWESWI — 1 class-type parameter(s) passed by value (ObsACE_SWESWI(std::string line)): `const T&` unless the function stores/moves it (verify: enums are fine by value).
- **C05 low** `src/instrumentsACE.h:79` ObsACE_SWESWI — 4 function(s) whose result is the point of calling them lack `[[nodiscard]]` (clone, exportBinary, importBinary, toString) — e.g. a dropped `bool` from an I/O function is a silent failure.
- **C02 low** `src/instrumentsACE.h:96` ObsACE_MAG_4min — 2 class-type parameter(s) passed by value (ObsACE_MAG_4min(std::string line), ObsACE_MAG_4min(Vec3D posSC_HAE)): `const T&` unless the function stores/moves it (verify: enums are fine by value).
- **C05 low** `src/instrumentsACE.h:107` ObsACE_MAG_4min — 3 function(s) whose result is the point of calling them lack `[[nodiscard]]` (clone, exportBinary, importBinary) — e.g. a dropped `bool` from an I/O function is a silent failure.
- **C05 low** `src/instrumentsACE.h:135` InstACE_SWEPAM_full — 1 function(s) whose result is the point of calling them lack `[[nodiscard]]` (getPos) — e.g. a dropped `bool` from an I/O function is a silent failure.
- **C05 low** `src/instrumentsACE.h:155` InstACE_SWESWI — 1 function(s) whose result is the point of calling them lack `[[nodiscard]]` (getPos) — e.g. a dropped `bool` from an I/O function is a silent failure.

## Cleanup (3)
- **L04 low** `src/instrumentsACE.cpp:186` instrumentsACE.cpp — 6 write(s) to std streams outside dump/print functions (L186, L409, L578, L690, L796, L832): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L06 low** `src/instrumentsACE.cpp:559` instrumentsACE.cpp — marker: TODO samplePeriod
- **L01 info** `src/instrumentsACE.cpp:11` instrumentsACE.cpp — `using namespace std` at file scope in a source file (acceptable; keep it out of headers).

## Documentation (13)
- **D01 medium** `src/instrumentsACE.h:17` ObsACE_SWEPAM_full — class ObsACE_SWEPAM_full has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `src/instrumentsACE.h:29` ObsACE_SWEPAM_full — 9/19 public members undocumented: ObsACE_SWEPAM_full (L29), ObsACE_SWEPAM_full (L30), ~ObsACE_SWEPAM_full (L31), operator= (L33), operator+= (L35), clone (L40), exportBinary (L45), importBinary (L47), dump (L49).
- **D01 medium** `src/instrumentsACE.h:52` ObsACE_SWESWI — class ObsACE_SWESWI has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `src/instrumentsACE.h:68` ObsACE_SWESWI — 10/23 public members undocumented: ObsACE_SWESWI (L68), ObsACE_SWESWI (L69), ~ObsACE_SWESWI (L70), operator= (L72), operator+= (L74), clone (L79), exportBinary (L84), importBinary (L86), dump (L88), toString (L90).
- **D01 medium** `src/instrumentsACE.h:93` ObsACE_MAG_4min — class ObsACE_MAG_4min has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `src/instrumentsACE.h:96` ObsACE_MAG_4min — 9/10 public members undocumented: ObsACE_MAG_4min (L96), ObsACE_MAG_4min (L97), ~ObsACE_MAG_4min (L98), operator= (L100), operator+= (L102), clone (L107), exportBinary (L109), importBinary (L111), dump (L113).
- **D01 medium** `src/instrumentsACE.h:126` InstACE_SWEPAM_full — class InstACE_SWEPAM_full has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `src/instrumentsACE.h:129` InstACE_SWEPAM_full — 6/8 public members undocumented: InstACE_SWEPAM_full (L129), InstACE_SWEPAM_full (L130), ~InstACE_SWEPAM_full (L131), operator= (L133), loadObservationsVirtual (L138), dump (L143).
- **D01 medium** `src/instrumentsACE.h:146` InstACE_SWESWI — class InstACE_SWESWI has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `src/instrumentsACE.h:149` InstACE_SWESWI — 6/8 public members undocumented: InstACE_SWESWI (L149), InstACE_SWESWI (L150), ~InstACE_SWESWI (L151), operator= (L153), loadObservationsVirtual (L158), dump (L163).
- **D01 medium** `src/instrumentsACE.h:166` InstACE_MAG_4min — class InstACE_MAG_4min has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `src/instrumentsACE.h:169` InstACE_MAG_4min — 6/7 public members undocumented: InstACE_MAG_4min (L169), InstACE_MAG_4min (L170), ~InstACE_MAG_4min (L171), operator= (L173), loadObservationsVirtual (L175), dump (L180).
- **D04 low** `src/instrumentsACE.h:1` instrumentsACE.h — no `\file` block: without it Doxygen documents none of the file's free functions.

## Tests (1)
- **T01 high** `src/instrumentsACE.h:1` ObsACE_SWEPAM_full, ObsACE_SWESWI, ObsACE_MAG_4min, InstACE_SWEPAM_full, InstACE_SWESWI, InstACE_MAG_4min — no test file references ObsACE_SWEPAM_full, ObsACE_SWESWI, ObsACE_MAG_4min, InstACE_SWEPAM_full, InstACE_SWESWI, InstACE_MAG_4min (project test framework: gtest; installed: gtest, gtest_main, boost).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
