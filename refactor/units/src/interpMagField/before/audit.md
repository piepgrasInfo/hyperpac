# Audit: src/interpMagField.h + src/interpMagField.cpp

Score **61** (high 2 · medium 12 · low 27 · info 3) · classes: InterplanetaryMagField, TrackedMagline · public API documented 37% (29/77) · tests: tests/test_hcStarSystem.cpp:14

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `nullptr` · indent `mixed` · float alias `hcFloat` · errors `mixed (30 throw, 719 error returns)`

## Structure (8)
- **S01 medium** `src/interpMagField.h:22` InterplanetaryMagField — rule of five incomplete: user-defined dtor; missing move_assign/move_ctor (no move operations: every return/insert copies the owned buffers) — prefer the rule of zero (std::vector/unique_ptr members, then `= default` or nothing); otherwise declare all five.
- **S07 medium** `src/interpMagField.h:93` InterplanetaryMagField — two-phase initialisation (initNULL(), clear(), init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S07 medium** `src/interpMagField.h:171` TrackedMagline — two-phase initialisation (init(), initNULL(), clear()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S09 low** `src/interpMagField.h:27` InterplanetaryMagField — 42 public data member(s) (overlay, sourceSurfaceIMG, photosphereIMG, sourceSurfaceIMG_fn, photosphereIMG_fn, labelTime …) next to 15 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S08 low** `src/interpMagField.h:28` InterplanetaryMagField — 38 fundamental/pointer member(s) without default member initializer (sourceSurfaceIMG, photosphereIMG, labelTime, labelCR, labelInstrument, labelModel, labelMethod, labelGroup …): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S06 low** `src/interpMagField.h:97` InterplanetaryMagField — 4 virtual function(s) in a derived class without `override` (update, draw, control, dump): verify which ones override a base member and mark them.
- **S08 low** `src/interpMagField.h:150` TrackedMagline — 8 fundamental/pointer member(s) without default member initializer (magfield, solution, magline, invPos, photScribble, ssScribble, maglineAppended, scribblesAppended): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S09 low** `src/interpMagField.h:150` TrackedMagline — 8 public data member(s) (magfield, solution, magline, invPos, photScribble, ssScribble …) next to 9 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*

## Memory (7)
- **M01 high** `src/interpMagField.h:28` InterplanetaryMagField — owning raw pointer member(s): sourceSurfaceIMG (hcMenuScribbleImage *), photosphereIMG (hcMenuScribbleImage *), labelTime (hcMenuLabel *), labelCR (hcMenuLabel *), labelInstrument (hcMenuLabel *), labelModel (hcMenuLabel *), labelMethod (hcMenuLabel *), labelGroup (hcMenuLabel *), labelGrid (hcMenuLabel *), labelIDstring (hcMenuLabel *), subSolarPoint (hcScribble *), earthParkerBackmapped (hcScribble *), ulyssesParkerBackmapped (hcScribble *), stereoAbackmapped (hcScribble *), stereoBbackmapped (hcScribble *), flares (FlareContainer *), ulysses (hcDSpacecraft *). Replace with std::vector / std::array / std::unique_ptr so copy, move and destruction are generated correctly.
- **M01 high** `src/interpMagField.h:152` TrackedMagline — owning raw pointer member(s): magline (Magline3D *), photScribble (hcScribbleDot *), ssScribble (hcScribbleDot *). Replace with std::vector / std::array / std::unique_ptr so copy, move and destruction are generated correctly.
- **M02 medium** `src/interpMagField.cpp:83` interpMagField.cpp — 51 `new` and 5 `delete` expression(s) (L83, L89, L90, L278, L283, L314 … (+50)): each is an ownership decision made by hand — std::vector / std::make_unique / std::array.
- **M05 medium** `src/interpMagField.cpp:716` interpMagField.cpp — 9 C-style cast(s) (L716, L724, L735, L746 … (+5)): static_cast / narrowing made visible; a cast in numeric code often hides a type choice. *(verify)*
- **M04 low** `src/interpMagField.cpp:55` interpMagField.cpp — 92 use(s) of NULL: `nullptr` (L55, L56, L57, L59 … (+88)).
- **M08 low** `src/interpMagField.h:99` InterplanetaryMagField — 2 raw pointer parameter(s) in the public API (control(GLFWwindow *window), screenshotCompilation(GLFWwindow *window)): document ownership and nullability, or use references / std::span / std::vector&.
- **M08 low** `src/interpMagField.h:171` TrackedMagline — 2 raw pointer parameter(s) in the public API (init(InterplanetaryMagField *magfield), init(DPFSSsolution *solution)): document ownership and nullability, or use references / std::span / std::vector&.

## Const-correctness (4)
- **C01 medium** `src/interpMagField.h:192` TrackedMagline — 1 member function(s) look const-correct but are not declared const (verify each): dump (L192, body reads only).
- **C05 low** `src/interpMagField.h:95` InterplanetaryMagField — 2 function(s) whose result is the point of calling them lack `[[nodiscard]]` (init, initOverlay) — e.g. a dropped `bool` from an I/O function is a silent failure.
- **C02 low** `src/interpMagField.h:98` InterplanetaryMagField — 1 class-type parameter(s) passed by value (draw(GLuint programID)): `const T&` unless the function stores/moves it (verify: enums are fine by value).
- **C05 low** `src/interpMagField.h:177` TrackedMagline — 2 function(s) whose result is the point of calling them lack `[[nodiscard]]` (appendToSolution, removeFromSolution) — e.g. a dropped `bool` from an I/O function is a silent failure.

## Cleanup (19)
- **L09 medium** `src/interpMagField.cpp:622` InterplanetaryMagField::updateOverlay — 207-line function: extract the phases into named helpers (only with the characterization tests green).
- **L13 medium** `src/interpMagField.cpp:1233` interpMagField.cpp — exit() inside library code: return an error / throw so callers (and tests) can react (3, L1233, L1326, L1442).
- **L04 low** `src/interpMagField.cpp:96` interpMagField.cpp — 15 write(s) to std streams outside dump/print functions (L96, L121, L136, L151, L176, L177 … (+9)): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L09 low** `src/interpMagField.cpp:272` InterplanetaryMagField::init — 199-line function.
- **L06 low** `src/interpMagField.cpp:282` interpMagField.cpp — marker: TODO: activate for flares
- **L05 low** `src/interpMagField.cpp:315` interpMagField.cpp — commented-out code L315–L317: delete it (git remembers).
- **L05 low** `src/interpMagField.cpp:325` interpMagField.cpp — commented-out code L325–L326: delete it (git remembers).
- **L05 low** `src/interpMagField.cpp:596` interpMagField.cpp — commented-out code L596–L597: delete it (git remembers).
- **L05 low** `src/interpMagField.cpp:639` interpMagField.cpp — commented-out code L639–L642: delete it (git remembers).
- **L06 low** `src/interpMagField.cpp:656` interpMagField.cpp — marker: TODO strange error for hcSet<hcDOpjectND <> >
- **L09 low** `src/interpMagField.cpp:984` InterplanetaryMagField::screenshotCompilation — 150-line function.
- **L05 low** `src/interpMagField.cpp:1217` interpMagField.cpp — commented-out code L1217–L1218: delete it (git remembers).
- **L09 low** `src/interpMagField.cpp:1228` InterplanetaryMagField::computeRotationsAndExit — 160-line function.
- **L05 low** `src/interpMagField.cpp:1234` interpMagField.cpp — commented-out code L1234–L1245: delete it (git remembers).
- **L05 low** `src/interpMagField.cpp:1375` interpMagField.cpp — commented-out code L1375–L1380: delete it (git remembers).
- **L05 low** `src/interpMagField.cpp:1412` interpMagField.cpp — commented-out code L1412–L1413: delete it (git remembers).
- **L01 info** `src/interpMagField.cpp:27` interpMagField.cpp — `using namespace std` at file scope in a source file (acceptable; keep it out of headers).
- **L01 info** `src/interpMagField.cpp:30` interpMagField.cpp — `using namespace fs` at file scope in a source file (acceptable; keep it out of headers).
- **L01 info** `src/interpMagField.cpp:31` interpMagField.cpp — `using namespace boost` at file scope in a source file (acceptable; keep it out of headers).

## Documentation (6)
- **D01 medium** `src/interpMagField.h:22` InterplanetaryMagField — class InterplanetaryMagField has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `src/interpMagField.h:27` InterplanetaryMagField — 45/59 public members undocumented: overlay (L27), sourceSurfaceIMG (L28), photosphereIMG (L29), sourceSurfaceIMG_fn (L30), photosphereIMG_fn (L31), labelTime (L35), labelCR (L36), labelInstrument (L37), labelModel (L38), labelMethod (L39), labelGroup (L40), labelGrid (L41) ….
- **D01 medium** `src/interpMagField.h:147` TrackedMagline — class TrackedMagline has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `src/interpMagField.h:174` TrackedMagline — 3/18 public members undocumented: initNULL (L174), clear (L175), dump (L192).
- **D04 low** `src/interpMagField.h:1` interpMagField.h — no `\file` block: without it Doxygen documents none of the file's free functions.
- **D05 low** `src/interpMagField.h:115` InterplanetaryMagField — 1 doc comment(s) without \brief while AUTOBRIEF is off in the Doxyfile: they render with an empty summary line (screenshot).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
