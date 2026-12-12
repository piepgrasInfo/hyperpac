# Audit: src/instrumentsSTEREO.h + src/instrumentsSTEREO.cpp

Score **65** (high 1 · medium 18 · low 24 · info 1) · classes: ObsSTEREO_PLASTIC_1min, ObsSTEREO_MAG_1min, InstSTEREO_PLASTIC_1min, InstSTEREO_MAG_1min · public API documented 10% (4/38) · tests: none

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `mixed` · indent `mixed` · float alias `hcFloat` · errors `mixed (29 throw, 675 error returns)`

## Structure (23)
- **S01 medium** `src/instrumentsSTEREO.h:9` ObsSTEREO_PLASTIC_1min — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S02 medium** `src/instrumentsSTEREO.h:16` ObsSTEREO_PLASTIC_1min — constructor `ObsSTEREO_PLASTIC_1min(std::string line="")` is callable with one argument and not `explicit`: `ObsSTEREO_PLASTIC_1min x = line;` compiles silently.
- **S01 medium** `src/instrumentsSTEREO.h:68` ObsSTEREO_MAG_1min — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S02 medium** `src/instrumentsSTEREO.h:74` ObsSTEREO_MAG_1min — constructor `ObsSTEREO_MAG_1min(std::string line="")` is callable with one argument and not `explicit`: `ObsSTEREO_MAG_1min x = line;` compiles silently.
- **S01 medium** `src/instrumentsSTEREO.h:118` InstSTEREO_PLASTIC_1min — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S02 medium** `src/instrumentsSTEREO.h:121` InstSTEREO_PLASTIC_1min — constructor `InstSTEREO_PLASTIC_1min(const std::string &directory="", hcSpacecraft *spacecraft=NULL)` is callable with one argument and not `explicit`: `InstSTEREO_PLASTIC_1min x = directory;` compiles silently.
- **S01 medium** `src/instrumentsSTEREO.h:135` InstSTEREO_MAG_1min — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S02 medium** `src/instrumentsSTEREO.h:138` InstSTEREO_MAG_1min — constructor `InstSTEREO_MAG_1min(const std::string &directory="", hcSpacecraft *spacecraft=NULL)` is callable with one argument and not `explicit`: `InstSTEREO_MAG_1min x = directory;` compiles silently.
- **S09 low** `src/instrumentsSTEREO.h:13` ObsSTEREO_PLASTIC_1min — 1 public data member(s) (pos_HAE) next to 5 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S04 low** `src/instrumentsSTEREO.h:17` ObsSTEREO_PLASTIC_1min — copy constructor delegates to operator=: the assignment must then cope with an unconstructed object. Initialise members in the initializer list instead.
- **S01 low** `src/instrumentsSTEREO.h:18` ObsSTEREO_PLASTIC_1min — empty user-provided destructor: it suppresses implicit move operations — `= default` or remove it.
- **S06 low** `src/instrumentsSTEREO.h:24` ObsSTEREO_PLASTIC_1min — 2 virtual function(s) in a derived class without `override` (operator/=, importBinary): verify which ones override a base member and mark them.
- **S08 low** `src/instrumentsSTEREO.h:71` ObsSTEREO_MAG_1min — 1 fundamental/pointer member(s) without default member initializer (b_abs): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S09 low** `src/instrumentsSTEREO.h:71` ObsSTEREO_MAG_1min — 2 public data member(s) (b_abs, pos_HAE) next to 4 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S04 low** `src/instrumentsSTEREO.h:75` ObsSTEREO_MAG_1min — copy constructor delegates to operator=: the assignment must then cope with an unconstructed object. Initialise members in the initializer list instead.
- **S01 low** `src/instrumentsSTEREO.h:76` ObsSTEREO_MAG_1min — empty user-provided destructor: it suppresses implicit move operations — `= default` or remove it.
- **S06 low** `src/instrumentsSTEREO.h:82` ObsSTEREO_MAG_1min — 2 virtual function(s) in a derived class without `override` (operator/=, importBinary): verify which ones override a base member and mark them.
- **S04 low** `src/instrumentsSTEREO.h:122` InstSTEREO_PLASTIC_1min — copy constructor delegates to operator=: the assignment must then cope with an unconstructed object. Initialise members in the initializer list instead.
- **S01 low** `src/instrumentsSTEREO.h:123` InstSTEREO_PLASTIC_1min — empty user-provided destructor: it suppresses implicit move operations — `= default` or remove it.
- **S06 low** `src/instrumentsSTEREO.h:127` InstSTEREO_PLASTIC_1min — 1 virtual function(s) in a derived class without `override` (loadObservationsVirtual): verify which ones override a base member and mark them.
- **S04 low** `src/instrumentsSTEREO.h:139` InstSTEREO_MAG_1min — copy constructor delegates to operator=: the assignment must then cope with an unconstructed object. Initialise members in the initializer list instead.
- **S01 low** `src/instrumentsSTEREO.h:140` InstSTEREO_MAG_1min — empty user-provided destructor: it suppresses implicit move operations — `= default` or remove it.
- **S06 low** `src/instrumentsSTEREO.h:144` InstSTEREO_MAG_1min — 1 virtual function(s) in a derived class without `override` (loadObservationsVirtual): verify which ones override a base member and mark them.

## Memory (3)
- **M02 medium** `src/instrumentsSTEREO.cpp:115` instrumentsSTEREO.cpp — 4 `new` and 0 `delete` expression(s) (L115, L435, L784, L903): each is an ownership decision made by hand — std::vector / std::make_unique / std::array.
- **M09 low** `src/instrumentsSTEREO.cpp:443` instrumentsSTEREO.cpp — 2 byte-reinterpreting cast(s) for binary I/O (L443, L458): static_assert(std::is_trivially_copyable_v<T>), document the on-disk format and endianness, and version it.
- **M04 low** `src/instrumentsSTEREO.h:121` instrumentsSTEREO.h — 2 use(s) of NULL: `nullptr` (L121, L138).

## Const-correctness (4)
- **C02 low** `src/instrumentsSTEREO.h:16` ObsSTEREO_PLASTIC_1min — 1 class-type parameter(s) passed by value (ObsSTEREO_PLASTIC_1min(std::string line)): `const T&` unless the function stores/moves it (verify: enums are fine by value).
- **C05 low** `src/instrumentsSTEREO.h:27` ObsSTEREO_PLASTIC_1min — 4 function(s) whose result is the point of calling them lack `[[nodiscard]]` (clone, getSpeed, exportBinary, importBinary) — e.g. a dropped `bool` from an I/O function is a silent failure.
- **C02 low** `src/instrumentsSTEREO.h:74` ObsSTEREO_MAG_1min — 1 class-type parameter(s) passed by value (ObsSTEREO_MAG_1min(std::string line)): `const T&` unless the function stores/moves it (verify: enums are fine by value).
- **C05 low** `src/instrumentsSTEREO.h:85` ObsSTEREO_MAG_1min — 3 function(s) whose result is the point of calling them lack `[[nodiscard]]` (clone, exportBinary, importBinary) — e.g. a dropped `bool` from an I/O function is a silent failure.

## Cleanup (4)
- **L04 low** `src/instrumentsSTEREO.cpp:138` instrumentsSTEREO.cpp — 6 write(s) to std streams outside dump/print functions (L138, L372, L453, L731, L831, L890): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L05 low** `src/instrumentsSTEREO.cpp:205` instrumentsSTEREO.cpp — commented-out code L205–L206: delete it (git remembers).
- **L05 low** `src/instrumentsSTEREO.cpp:394` instrumentsSTEREO.cpp — commented-out code L394–L395: delete it (git remembers).
- **L01 info** `src/instrumentsSTEREO.cpp:11` instrumentsSTEREO.cpp — `using namespace std` at file scope in a source file (acceptable; keep it out of headers).

## Documentation (9)
- **D04 medium** `src/instrumentsSTEREO.h:1` instrumentsSTEREO.h — no `\file` block although the header declares 1 free function(s) (unpackPlasticFiles): without it Doxygen documents none of the file's free functions.
- **D01 medium** `src/instrumentsSTEREO.h:9` ObsSTEREO_PLASTIC_1min — class ObsSTEREO_PLASTIC_1min has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `src/instrumentsSTEREO.h:13` ObsSTEREO_PLASTIC_1min — 11/12 public members undocumented: pos_HAE (L13), ObsSTEREO_PLASTIC_1min (L16), ObsSTEREO_PLASTIC_1min (L17), ~ObsSTEREO_PLASTIC_1min (L18), operator= (L20), operator+= (L22), clone (L27), getSpeed (L29), exportBinary (L31), importBinary (L33), dump (L35).
- **D01 medium** `src/instrumentsSTEREO.h:68` ObsSTEREO_MAG_1min — class ObsSTEREO_MAG_1min has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `src/instrumentsSTEREO.h:71` ObsSTEREO_MAG_1min — 11/12 public members undocumented: b_abs (L71), pos_HAE (L72), ObsSTEREO_MAG_1min (L74), ObsSTEREO_MAG_1min (L75), ~ObsSTEREO_MAG_1min (L76), operator= (L78), operator+= (L80), clone (L85), exportBinary (L87), importBinary (L89), dump (L91).
- **D01 medium** `src/instrumentsSTEREO.h:118` InstSTEREO_PLASTIC_1min — class InstSTEREO_PLASTIC_1min has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `src/instrumentsSTEREO.h:121` InstSTEREO_PLASTIC_1min — 6/7 public members undocumented: InstSTEREO_PLASTIC_1min (L121), InstSTEREO_PLASTIC_1min (L122), ~InstSTEREO_PLASTIC_1min (L123), operator= (L125), loadObservationsVirtual (L127), dump (L132).
- **D01 medium** `src/instrumentsSTEREO.h:135` InstSTEREO_MAG_1min — class InstSTEREO_MAG_1min has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `src/instrumentsSTEREO.h:138` InstSTEREO_MAG_1min — 6/7 public members undocumented: InstSTEREO_MAG_1min (L138), InstSTEREO_MAG_1min (L139), ~InstSTEREO_MAG_1min (L140), operator= (L142), loadObservationsVirtual (L144), dump (L149).

## Tests (1)
- **T01 high** `src/instrumentsSTEREO.h:1` ObsSTEREO_PLASTIC_1min, ObsSTEREO_MAG_1min, InstSTEREO_PLASTIC_1min, InstSTEREO_MAG_1min — no test file references ObsSTEREO_PLASTIC_1min, ObsSTEREO_MAG_1min, InstSTEREO_PLASTIC_1min, InstSTEREO_MAG_1min (project test framework: gtest; installed: gtest, gtest_main, boost).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
