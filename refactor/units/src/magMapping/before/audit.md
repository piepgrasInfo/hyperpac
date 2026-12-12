# Audit: src/magMapping.h + src/magMapping.cpp

Score **81** (high 1 · medium 13 · low 50 · info 1) · classes: threadParameterMagMapping, MagMapping · public API documented 74% (35/47) · tests: tests/test_pfssSolution.cpp:208

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `nullptr` · indent `mixed` · float alias `hcFloat` · errors `mixed (30 throw, 709 error returns)`

## Structure (7)
- **S01 medium** `src/magMapping.h:55` MagMapping — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor (no move operations: every return/insert copies the owned buffers) — prefer the rule of zero (std::vector/unique_ptr members, then `= default` or nothing); otherwise declare all five.
- **S07 medium** `src/magMapping.h:80` MagMapping — two-phase initialisation (init(), initNULL(), clear()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S08 low** `src/magMapping.h:26` threadParameterMagMapping — 7 fundamental/pointer member(s) without default member initializer (threadID, runningMutex, grid, numRunningThreads, threadRunning, magline, posStart): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S09 low** `src/magMapping.h:58` MagMapping — 7 public data member(s) (info, sinLatFormat, maxSinLat, compCoords, numTheta, numPhi …) next to 24 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S08 low** `src/magMapping.h:59` MagMapping — 8 fundamental/pointer member(s) without default member initializer (sinLatFormat, maxSinLat, compCoords, numTheta, numPhi, maglines, coords, height): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S04 low** `src/magMapping.h:67` MagMapping — copy constructor delegates to operator=: the assignment must then cope with an unconstructed object. Initialise members in the initializer list instead.
- **S04 low** `src/magMapping.h:77` MagMapping — copy assignment is hand-written over owning pointers: copy-and-swap (or value members) gives the strong exception guarantee for free.

## Memory (10)
- **M01 high** `src/magMapping.h:64` MagMapping — owning raw pointer member(s): maglines (Magline **), coords (Vec3D *). Replace with std::vector / std::array / std::unique_ptr so copy, move and destruction are generated correctly.
- **M03 medium** `src/magMapping.cpp:94` magMapping.cpp — 20 call(s) to sprintf (L94, L758, L763, L774 … (+16)): std::format / std::ostringstream / snprintf.
- **M05 medium** `src/magMapping.cpp:123` magMapping.cpp — 4 C-style cast(s) (L123, L571, L985, L986): static_cast / narrowing made visible; a cast in numeric code often hides a type choice. *(verify)*
- **M02 medium** `src/magMapping.cpp:240` magMapping.cpp — 8 `new` and 8 `delete` expression(s) (L240, L241, L251, L374, L482, L483 … (+10)): each is an ownership decision made by hand — std::vector / std::make_unique / std::array.
- **M03 medium** `src/magMapping.cpp:759` magMapping.cpp — 25 call(s) to strcat (L759, L764, L766, L767 … (+21)): std::string.
- **M07 low** `src/magMapping.cpp:32` magMapping.cpp — 7 fixed char buffer(s) (L32, L93, L751, L752 … (+3)): std::string / std::array<char, N>.
- **M04 low** `src/magMapping.cpp:185` magMapping.cpp — 7 use(s) of NULL: `nullptr` (L185, L204, L205, L215 … (+3)).
- **M09 low** `src/magMapping.cpp:338` magMapping.cpp — 21 byte-reinterpreting cast(s) for binary I/O (L338, L340, L341, L342 … (+17)): static_assert(std::is_trivially_copyable_v<T>), document the on-disk format and endianness, and version it.
- **M08 low** `src/magMapping.h:37` threadParameterMagMapping — 6 raw pointer parameter(s) in the public API (init(volatile _Atomic_word *numRunningThreads), init(pthread_mutex_t * runningMutex), init(volatile _Atomic_word *threadRunning), init(SphericalGrid *grid), set(Magline *magline) …): document ownership and nullability, or use references / std::span / std::vector&.
- **M08 low** `src/magMapping.h:127` MagMapping — 3 raw pointer parameter(s) in the public API (createAtHeight_threadEntryPoint(void *parameter), createMappingHeader(hcFloat *otherHeights), exportASCII(hcFloat *heights)): document ownership and nullability, or use references / std::span / std::vector&.

## Const-correctness (3)
- **C01 medium** `src/magMapping.h:91` MagMapping — 5 member function(s) look const-correct but are not declared const (verify each): getNumTheta (L91, body reads only), getNumPhi (L92, body reads only), createMappingHeader (L130, body reads only), getExpansionFactorComment (L133, by name; no body found), index (L165, body reads only).
- **C05 low** `src/magMapping.h:88` MagMapping — 14 function(s) whose result is the point of calling them lack `[[nodiscard]]` (isComputed, setCoords, getHeight, exportBinary, importBinary, createAtHeight, createAtHeight_SP, createAtHeight_MP …) — e.g. a dropped `bool` from an I/O function is a silent failure.
- **C02 low** `src/magMapping.h:139` MagMapping — 3 class-type parameter(s) passed by value (exportImageFootpoint(std::string filename), exportASCII(std::string filename), createProjectedView(const std::string fn)): `const T&` unless the function stores/moves it (verify: enums are fine by value).

## Cleanup (38)
- **L13 medium** `src/magMapping.cpp:188` magMapping.cpp — exit() inside library code: return an error / throw so callers (and tests) can react (3, L188, L683, L697).
- **L04 low** `src/magMapping.cpp:28` magMapping.cpp — 18 write(s) to std streams outside dump/print functions (L28, L187, L193, L415, L438, L512 … (+12)): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L10 low** `src/magMapping.cpp:157` MagMapping::MagMapping — 7 parameters: group them in a struct (options object).
- **L11 low** `src/magMapping.cpp:157` MagMapping::MagMapping — 2 bool parameters (sinLatFormat, compCoords): call sites read `f(true, false)`; an enum class per flag.
- **L10 low** `src/magMapping.cpp:227` MagMapping::init — 7 parameters: group them in a struct (options object).
- **L11 low** `src/magMapping.cpp:227` MagMapping::init — 2 bool parameters (sinLatFormat, compCoords): call sites read `f(true, false)`; an enum class per flag.
- **L06 low** `src/magMapping.cpp:233` magMapping.cpp — marker: TODO: non sine-latitude?
- **L06 low** `src/magMapping.cpp:275` magMapping.cpp — marker: TODO: insert in hcTools?
- **L06 low** `src/magMapping.cpp:362` magMapping.cpp — marker: TODO this does not really work if MagMapping was created with hcFloat==float and is loaded with hcFl
- **L05 low** `src/magMapping.cpp:383` magMapping.cpp — commented-out code L383–L384: delete it (git remembers).
- **L10 low** `src/magMapping.cpp:544` MagMapping::createAtHeight — 8 parameters: group them in a struct (options object).
- **L11 low** `src/magMapping.cpp:544` MagMapping::createAtHeight — 2 bool parameters (sinLatFormatIn, compCoords): call sites read `f(true, false)`; an enum class per flag.
- **L10 low** `src/magMapping.cpp:581` MagMapping::createAtHeight_SP — 8 parameters: group them in a struct (options object).
- **L11 low** `src/magMapping.cpp:581` MagMapping::createAtHeight_SP — 2 bool parameters (sinLatFormat, compCoords): call sites read `f(true, false)`; an enum class per flag.
- **L09 low** `src/magMapping.cpp:607` MagMapping::createAtHeight_MP — 115-line function.
- **L10 low** `src/magMapping.cpp:607` MagMapping::createAtHeight_MP — 8 parameters: group them in a struct (options object).
- **L11 low** `src/magMapping.cpp:607` MagMapping::createAtHeight_MP — 2 bool parameters (sinLatFormat, compCoords): call sites read `f(true, false)`; an enum class per flag.
- **L13 low** `src/magMapping.cpp:715` magMapping.cpp — sleep() (1, L715).
- **L10 low** `src/magMapping.cpp:749` MagMapping::createMappingHeader — 6 parameters: group them in a struct (options object).
- **L09 low** `src/magMapping.cpp:846` MagMapping::exportImageMagfield — 112-line function.
- **L05 low** `src/magMapping.cpp:941` magMapping.cpp — commented-out code L941–L942: delete it (git remembers).
- **L06 low** `src/magMapping.cpp:976` magMapping.cpp — marker: TODO symmetric
- **L05 low** `src/magMapping.cpp:1164` magMapping.cpp — commented-out code L1164–L1165: delete it (git remembers).
- **L05 low** `src/magMapping.cpp:1402` magMapping.cpp — commented-out code L1402–L1403: delete it (git remembers).
- **L08 low** `src/magMapping.h:16` magMapping.h — 1 typedef(s): `using X = ...;` (L16).
- **L06 low** `src/magMapping.h:59` magMapping.h — marker: TODO not working) or sine(latitude) (true) 	*/
- **L10 low** `src/magMapping.h:68` MagMapping::MagMapping — 7 parameters: group them in a struct (options object).
- **L11 low** `src/magMapping.h:68` MagMapping::MagMapping — 2 bool parameters (sinLatFormat, compCoords).
- **L10 low** `src/magMapping.h:80` MagMapping::init — 7 parameters: group them in a struct (options object).
- **L11 low** `src/magMapping.h:80` MagMapping::init — 2 bool parameters (sinLatFormat, compCoords).
- **L10 low** `src/magMapping.h:115` MagMapping::createAtHeight — 8 parameters: group them in a struct (options object).
- **L11 low** `src/magMapping.h:115` MagMapping::createAtHeight — 2 bool parameters (sinLatFormat, compCoords).
- **L10 low** `src/magMapping.h:119` MagMapping::createAtHeight_SP — 8 parameters: group them in a struct (options object).
- **L11 low** `src/magMapping.h:119` MagMapping::createAtHeight_SP — 2 bool parameters (sinLatFormat, compCoords).
- **L10 low** `src/magMapping.h:123` MagMapping::createAtHeight_MP — 8 parameters: group them in a struct (options object).
- **L11 low** `src/magMapping.h:123` MagMapping::createAtHeight_MP — 2 bool parameters (sinLatFormat, compCoords).
- **L10 low** `src/magMapping.h:130` MagMapping::createMappingHeader — 6 parameters: group them in a struct (options object).
- **L01 info** `src/magMapping.cpp:18` magMapping.cpp — `using namespace std` at file scope in a source file (acceptable; keep it out of headers).

## Documentation (7)
- **D04 medium** `src/magMapping.h:1` magMapping.h — no `\file` block although the header declares 2 free function(s) (convertMagMap2bmp, drawEcliptic): without it Doxygen documents none of the file's free functions.
- **D01 medium** `src/magMapping.h:24` threadParameterMagMapping — class threadParameterMagMapping has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `src/magMapping.h:26` threadParameterMagMapping — 8/10 public members undocumented: threadID (L26), runningMutex (L27), grid (L28), numRunningThreads (L29), threadRunning (L30), threadParameterMagMapping (L35), init (L37), set (L47).
- **D01 medium** `src/magMapping.h:55` MagMapping — class MagMapping has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `src/magMapping.h:58` MagMapping — 4/37 public members undocumented: info (L58), getNumTheta (L91), getNumPhi (L92), createProjectedView (L155).
- **D05 low** `src/magMapping.h:100` MagMapping — 2 doc comment(s) without \brief while AUTOBRIEF is off in the Doxyfile: they render with an empty summary line (getHeight, getExpansionFactorComment).
- **D02 low** `src/magMapping.h:162` MagMapping — 2 non-public member(s) undocumented.

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
