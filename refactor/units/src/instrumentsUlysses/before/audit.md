# Audit: src/instrumentsUlysses.h + src/instrumentsUlysses.cpp

Score **99** (high 1 · medium 27 · low 40 · info 1) · classes: ObsULYSSES_SWICS, ObsULYSSES_SWOOPS, ObsULYSSES_VHMFGM, InstULYSSES_SWICS, InstULYSSES_SWOOPS, InstULYSSES_VHMFGM · public API documented 40% (32/80) · tests: tests/test_instrument.cpp:10

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `mixed` · indent `mixed` · float alias `hcFloat` · errors `mixed (29 throw, 672 error returns)`

## Structure (36)
- **S01 medium** `src/instrumentsUlysses.h:18` ObsULYSSES_SWICS — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S02 medium** `src/instrumentsUlysses.h:48` ObsULYSSES_SWICS — constructor `ObsULYSSES_SWICS(std::string line="")` is callable with one argument and not `explicit`: `ObsULYSSES_SWICS x = line;` compiles silently.
- **S01 medium** `src/instrumentsUlysses.h:66` ObsULYSSES_SWOOPS — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S02 medium** `src/instrumentsUlysses.h:76` ObsULYSSES_SWOOPS — constructor `ObsULYSSES_SWOOPS(std::string line="")` is callable with one argument and not `explicit`: `ObsULYSSES_SWOOPS x = line;` compiles silently.
- **S01 medium** `src/instrumentsUlysses.h:96` ObsULYSSES_VHMFGM — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S02 medium** `src/instrumentsUlysses.h:102` ObsULYSSES_VHMFGM — constructor `ObsULYSSES_VHMFGM(std::string line="", Vec3D posSC_HAE=Vec3D(0.0,0.0,0.0))` is callable with one argument and not `explicit`: `ObsULYSSES_VHMFGM x = line;` compiles silently.
- **S01 medium** `src/instrumentsUlysses.h:128` InstULYSSES_SWICS — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S02 medium** `src/instrumentsUlysses.h:131` InstULYSSES_SWICS — constructor `InstULYSSES_SWICS(const std::string &directory="", hcSpacecraft *spacecraft=NULL)` is callable with one argument and not `explicit`: `InstULYSSES_SWICS x = directory;` compiles silently.
- **S01 medium** `src/instrumentsUlysses.h:145` InstULYSSES_SWOOPS — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S02 medium** `src/instrumentsUlysses.h:148` InstULYSSES_SWOOPS — constructor `InstULYSSES_SWOOPS(const std::string &directory="", hcSpacecraft *spacecraft=NULL)` is callable with one argument and not `explicit`: `InstULYSSES_SWOOPS x = directory;` compiles silently.
- **S01 medium** `src/instrumentsUlysses.h:162` InstULYSSES_VHMFGM — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S02 medium** `src/instrumentsUlysses.h:165` InstULYSSES_VHMFGM — constructor `InstULYSSES_VHMFGM(const std::string &directory="", hcSpacecraft *spacecraft=NULL)` is callable with one argument and not `explicit`: `InstULYSSES_VHMFGM x = directory;` compiles silently.
- **S08 low** `src/instrumentsUlysses.h:21` ObsULYSSES_SWICS — 24 fundamental/pointer member(s) without default member initializer (densAlpha, densC6, densO6, densNE8, densMG10, densSI9, densSI10, densFE11 …): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S09 low** `src/instrumentsUlysses.h:21` ObsULYSSES_SWICS — 24 public data member(s) (densAlpha, densC6, densO6, densNE8, densMG10, densSI9 …) next to 3 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S04 low** `src/instrumentsUlysses.h:49` ObsULYSSES_SWICS — copy constructor delegates to operator=: the assignment must then cope with an unconstructed object. Initialise members in the initializer list instead.
- **S01 low** `src/instrumentsUlysses.h:50` ObsULYSSES_SWICS — empty user-provided destructor: it suppresses implicit move operations — `= default` or remove it.
- **S06 low** `src/instrumentsUlysses.h:56` ObsULYSSES_SWICS — 1 virtual function(s) in a derived class without `override` (operator/=): verify which ones override a base member and mark them.
- **S09 low** `src/instrumentsUlysses.h:69` ObsULYSSES_SWOOPS — 6 public data member(s) (pos_HAE, densProt, densAlpha, tempLarge, tempSmall, condition) next to 4 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S08 low** `src/instrumentsUlysses.h:70` ObsULYSSES_SWOOPS — 5 fundamental/pointer member(s) without default member initializer (densProt, densAlpha, tempLarge, tempSmall, condition): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S04 low** `src/instrumentsUlysses.h:77` ObsULYSSES_SWOOPS — copy constructor delegates to operator=: the assignment must then cope with an unconstructed object. Initialise members in the initializer list instead.
- **S01 low** `src/instrumentsUlysses.h:78` ObsULYSSES_SWOOPS — empty user-provided destructor: it suppresses implicit move operations — `= default` or remove it.
- **S06 low** `src/instrumentsUlysses.h:84` ObsULYSSES_SWOOPS — 1 virtual function(s) in a derived class without `override` (operator/=): verify which ones override a base member and mark them.
- **S08 low** `src/instrumentsUlysses.h:99` ObsULYSSES_VHMFGM — 2 fundamental/pointer member(s) without default member initializer (mag, num): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S09 low** `src/instrumentsUlysses.h:99` ObsULYSSES_VHMFGM — 2 public data member(s) (mag, num) next to 2 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S04 low** `src/instrumentsUlysses.h:103` ObsULYSSES_VHMFGM — copy constructor delegates to operator=: the assignment must then cope with an unconstructed object. Initialise members in the initializer list instead.
- **S01 low** `src/instrumentsUlysses.h:104` ObsULYSSES_VHMFGM — empty user-provided destructor: it suppresses implicit move operations — `= default` or remove it.
- **S06 low** `src/instrumentsUlysses.h:110` ObsULYSSES_VHMFGM — 1 virtual function(s) in a derived class without `override` (operator/=): verify which ones override a base member and mark them.
- **S04 low** `src/instrumentsUlysses.h:132` InstULYSSES_SWICS — copy constructor delegates to operator=: the assignment must then cope with an unconstructed object. Initialise members in the initializer list instead.
- **S01 low** `src/instrumentsUlysses.h:133` InstULYSSES_SWICS — empty user-provided destructor: it suppresses implicit move operations — `= default` or remove it.
- **S06 low** `src/instrumentsUlysses.h:137` InstULYSSES_SWICS — 1 virtual function(s) in a derived class without `override` (loadObservationsVirtual): verify which ones override a base member and mark them.
- **S04 low** `src/instrumentsUlysses.h:149` InstULYSSES_SWOOPS — copy constructor delegates to operator=: the assignment must then cope with an unconstructed object. Initialise members in the initializer list instead.
- **S01 low** `src/instrumentsUlysses.h:150` InstULYSSES_SWOOPS — empty user-provided destructor: it suppresses implicit move operations — `= default` or remove it.
- **S06 low** `src/instrumentsUlysses.h:154` InstULYSSES_SWOOPS — 1 virtual function(s) in a derived class without `override` (loadObservationsVirtual): verify which ones override a base member and mark them.
- **S04 low** `src/instrumentsUlysses.h:166` InstULYSSES_VHMFGM — copy constructor delegates to operator=: the assignment must then cope with an unconstructed object. Initialise members in the initializer list instead.
- **S01 low** `src/instrumentsUlysses.h:167` InstULYSSES_VHMFGM — empty user-provided destructor: it suppresses implicit move operations — `= default` or remove it.
- **S06 low** `src/instrumentsUlysses.h:171` InstULYSSES_VHMFGM — 1 virtual function(s) in a derived class without `override` (loadObservationsVirtual): verify which ones override a base member and mark them.

## Memory (3)
- **M02 medium** `src/instrumentsUlysses.cpp:186` instrumentsUlysses.cpp — 7 `new` and 0 `delete` expression(s) (L186, L313, L441, L536, L646, L755 … (+1)): each is an ownership decision made by hand — std::vector / std::make_unique / std::array.
- **M05 low** `src/instrumentsUlysses.cpp:255` instrumentsUlysses.cpp — 1 C-style cast(s) (L255): static_cast / narrowing made visible; a cast in numeric code often hides a type choice. *(verify)*
- **M04 low** `src/instrumentsUlysses.h:131` instrumentsUlysses.h — 3 use(s) of NULL: `nullptr` (L131, L148, L165).

## Const-correctness (7)
- **C01 medium** `src/instrumentsUlysses.h:89` ObsULYSSES_SWOOPS — 1 member function(s) look const-correct but are not declared const (verify each): getPos (L89, body reads only).
- **C02 low** `src/instrumentsUlysses.h:48` ObsULYSSES_SWICS — 1 class-type parameter(s) passed by value (ObsULYSSES_SWICS(std::string line)): `const T&` unless the function stores/moves it (verify: enums are fine by value).
- **C05 low** `src/instrumentsUlysses.h:59` ObsULYSSES_SWICS — 2 function(s) whose result is the point of calling them lack `[[nodiscard]]` (clone, toString) — e.g. a dropped `bool` from an I/O function is a silent failure.
- **C02 low** `src/instrumentsUlysses.h:76` ObsULYSSES_SWOOPS — 1 class-type parameter(s) passed by value (ObsULYSSES_SWOOPS(std::string line)): `const T&` unless the function stores/moves it (verify: enums are fine by value).
- **C05 low** `src/instrumentsUlysses.h:87` ObsULYSSES_SWOOPS — 2 function(s) whose result is the point of calling them lack `[[nodiscard]]` (clone, toString) — e.g. a dropped `bool` from an I/O function is a silent failure.
- **C02 low** `src/instrumentsUlysses.h:102` ObsULYSSES_VHMFGM — 2 class-type parameter(s) passed by value (ObsULYSSES_VHMFGM(std::string line), ObsULYSSES_VHMFGM(Vec3D posSC_HAE)): `const T&` unless the function stores/moves it (verify: enums are fine by value).
- **C05 low** `src/instrumentsUlysses.h:113` ObsULYSSES_VHMFGM — 1 function(s) whose result is the point of calling them lack `[[nodiscard]]` (clone) — e.g. a dropped `bool` from an I/O function is a silent failure.

## Cleanup (10)
- **L13 high** `src/instrumentsUlysses.cpp:811` instrumentsUlysses.cpp — system(): shell injection surface and untestable; use the library API or std::filesystem (1, L811).
- **L06 low** `src/instrumentsUlysses.cpp:70` instrumentsUlysses.cpp — marker: TODO: this is not really sw speed
- **L06 low** `src/instrumentsUlysses.cpp:338` instrumentsUlysses.cpp — marker: TODO: HAE
- **L06 low** `src/instrumentsUlysses.cpp:339` instrumentsUlysses.cpp — marker: TODO: HAE
- **L06 low** `src/instrumentsUlysses.cpp:340` instrumentsUlysses.cpp — marker: TODO: HAE
- **L06 low** `src/instrumentsUlysses.cpp:434` instrumentsUlysses.cpp — marker: TODO is this not the number of total measurments made for averaging?
- **L06 low** `src/instrumentsUlysses.cpp:466` instrumentsUlysses.cpp — marker: TODO samplePeriod
- **L04 low** `src/instrumentsUlysses.cpp:484` instrumentsUlysses.cpp — 6 write(s) to std streams outside dump/print functions (L484, L594, L702, L804, L810, L826): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L06 low** `src/instrumentsUlysses.cpp:575` instrumentsUlysses.cpp — marker: TODO samplePeriod
- **L01 info** `src/instrumentsUlysses.cpp:12` instrumentsUlysses.cpp — `using namespace std` at file scope in a source file (acceptable; keep it out of headers).

## Documentation (13)
- **D04 medium** `src/instrumentsUlysses.h:1` instrumentsUlysses.h — no `\file` block although the header declares 1 free function(s) (unpackSWOOPS): without it Doxygen documents none of the file's free functions.
- **D01 medium** `src/instrumentsUlysses.h:18` ObsULYSSES_SWICS — class ObsULYSSES_SWICS has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `src/instrumentsUlysses.h:48` ObsULYSSES_SWICS — 8/33 public members undocumented: ObsULYSSES_SWICS (L48), ObsULYSSES_SWICS (L49), ~ObsULYSSES_SWICS (L50), operator= (L52), operator+= (L54), clone (L59), toString (L61), dump (L63).
- **D01 medium** `src/instrumentsUlysses.h:66` ObsULYSSES_SWOOPS — class ObsULYSSES_SWOOPS has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `src/instrumentsUlysses.h:69` ObsULYSSES_SWOOPS — 15/16 public members undocumented: pos_HAE (L69), densProt (L70), densAlpha (L71), tempLarge (L72), tempSmall (L73), condition (L74), ObsULYSSES_SWOOPS (L76), ObsULYSSES_SWOOPS (L77), ~ObsULYSSES_SWOOPS (L78), operator= (L80), operator+= (L82), clone (L87) ….
- **D01 medium** `src/instrumentsUlysses.h:96` ObsULYSSES_VHMFGM — class ObsULYSSES_VHMFGM has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `src/instrumentsUlysses.h:102` ObsULYSSES_VHMFGM — 7/10 public members undocumented: ObsULYSSES_VHMFGM (L102), ObsULYSSES_VHMFGM (L103), ~ObsULYSSES_VHMFGM (L104), operator= (L106), operator+= (L108), clone (L113), dump (L115).
- **D01 medium** `src/instrumentsUlysses.h:128` InstULYSSES_SWICS — class InstULYSSES_SWICS has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `src/instrumentsUlysses.h:131` InstULYSSES_SWICS — 6/7 public members undocumented: InstULYSSES_SWICS (L131), InstULYSSES_SWICS (L132), ~InstULYSSES_SWICS (L133), operator= (L135), loadObservationsVirtual (L137), dump (L142).
- **D01 medium** `src/instrumentsUlysses.h:145` InstULYSSES_SWOOPS — class InstULYSSES_SWOOPS has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `src/instrumentsUlysses.h:148` InstULYSSES_SWOOPS — 6/7 public members undocumented: InstULYSSES_SWOOPS (L148), InstULYSSES_SWOOPS (L149), ~InstULYSSES_SWOOPS (L150), operator= (L152), loadObservationsVirtual (L154), dump (L159).
- **D01 medium** `src/instrumentsUlysses.h:162` InstULYSSES_VHMFGM — class InstULYSSES_VHMFGM has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `src/instrumentsUlysses.h:165` InstULYSSES_VHMFGM — 6/7 public members undocumented: InstULYSSES_VHMFGM (L165), InstULYSSES_VHMFGM (L166), ~InstULYSSES_VHMFGM (L167), operator= (L169), loadObservationsVirtual (L171), dump (L176).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
