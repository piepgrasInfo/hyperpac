# Audit: engine/hcMenu.h + engine/hcMenu.cpp

Score **35** (high 0 · medium 0 · low 35 · info 1) · classes: hcMenuSizeStruct, hcMenuPayload, hcSlider, hcMenuLabel, hcMenuImage, hcMenuScribbleImage, hcCheckbox, hcMenuEntry, hcMenuLooseCollection, hcTable, hcMenu, hcMenu2D · public API documented 100% (157/157) · tests: tests/test_drawfunc.cpp:12, tests/test_hcMenu.cpp:18, tests/support/globals.cpp:14

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `mixed` · indent `mixed` · float alias `hcFloat` · errors `mixed (24 throw, 645 error returns)`

## Structure (15)
- **S09 low** `engine/hcMenu.h:39` hcMenuSizeStruct — 3 public data member(s) (aspectRatio, maxRelWidth, minRelWidth) next to 4 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S09 low** `engine/hcMenu.h:90` hcMenuPayload — 5 public data member(s) (position, size, externPrepare, externUpdate, imgDraw) next to 14 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S09 low** `engine/hcMenu.h:185` hcSlider — 1 public data member(s) (pos) next to 3 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S10 low** `engine/hcMenu.h:213` hcMenuLabel — mutable static data (font): global state that tests cannot isolate and that needs explicit init/clear calls. Prefer an instance passed in, a function-local static, or `static constexpr` for constants.
- **S09 low** `engine/hcMenu.h:214` hcMenuLabel — 3 public data member(s) (bgColor, textColor, text) next to 5 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S09 low** `engine/hcMenu.h:277` hcMenuImage — 2 public data member(s) (original, actual) next to 5 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S06 low** `engine/hcMenu.h:300` hcMenuImage — 2 virtual function(s) in a derived class without `override` (loadFromFile, loadSingleColor): verify which ones override a base member and mark them.
- **S09 low** `engine/hcMenu.h:320` hcMenuScribbleImage — 1 public data member(s) (scribbles) next to 8 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S10 low** `engine/hcMenu.h:382` hcCheckbox — mutable static data (imageUnchecked, imageChecked, drawImageUnchecked, drawImageChecked, imageOutputWidthUnchecked, imageOutputHeightUnchecked): global state that tests cannot isolate and that needs explicit init/clear calls. Prefer an instance passed in, a function-local static, or `static constexpr` for constants.
- **S09 low** `engine/hcMenu.h:393` hcCheckbox — 3 public data member(s) (active, checked, checked_last) next to 5 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S09 low** `engine/hcMenu.h:442` hcMenuEntry — 13 public data member(s) (payloads, activeCursor, scrollVert, scrollHorz, relPosSBVert, relPosSBHor …) next to 16 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S09 low** `engine/hcMenu.h:550` hcMenuLooseCollection — 1 public data member(s) (relLabelHeight) next to 7 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S09 low** `engine/hcMenu.h:608` hcTable — 12 public data member(s) (padding, numRows, numCols, pixWidthCellsReq, pixHeightCellsReq, pixWidthColsReq …) next to 8 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S05 low** `engine/hcMenu.h:694` hcMenu — virtual destructor but no other virtual member and nothing derives from hcMenu in the project: the class is not polymorphic; drop `virtual` (keeps the type trivially destructible-friendly) or document the intended inheritance. *(verify)*
- **S09 low** `engine/hcMenu.h:713` hcMenu2D — 9 public data member(s) (pixWidthReq, pixHeightReq, pixWidthActual, pixHeightActual, relPosition, font …) next to 5 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*

## Const-correctness (9)
- **C05 low** `engine/hcMenu.h:114` hcMenuPayload — 1 function(s) whose result is the point of calling them lack `[[nodiscard]]` (hasToBeRedrawn) — e.g. a dropped `bool` from an I/O function is a silent failure.
- **C05 low** `engine/hcMenu.h:241` hcMenuLabel — 2 function(s) whose result is the point of calling them lack `[[nodiscard]]` (hasToBeRedrawn, setText) — e.g. a dropped `bool` from an I/O function is a silent failure.
- **C05 low** `engine/hcMenu.h:287` hcMenuImage — 2 function(s) whose result is the point of calling them lack `[[nodiscard]]` (hasToBeRedrawn, loadFromFile) — e.g. a dropped `bool` from an I/O function is a silent failure.
- **C05 low** `engine/hcMenu.h:328` hcMenuScribbleImage — 4 function(s) whose result is the point of calling them lack `[[nodiscard]]` (loadFromFile, removeScribble, extractScribble, hasToBeRedrawn) — e.g. a dropped `bool` from an I/O function is a silent failure.
- **C05 low** `engine/hcMenu.h:417` hcCheckbox — 1 function(s) whose result is the point of calling them lack `[[nodiscard]]` (hasToBeRedrawn) — e.g. a dropped `bool` from an I/O function is a silent failure.
- **C05 low** `engine/hcMenu.h:568` hcMenuLooseCollection — 1 function(s) whose result is the point of calling them lack `[[nodiscard]]` (hasToBeRedrawn) — e.g. a dropped `bool` from an I/O function is a silent failure.
- **C05 low** `engine/hcMenu.h:643` hcTable — 1 function(s) whose result is the point of calling them lack `[[nodiscard]]` (hasToBeRedrawn) — e.g. a dropped `bool` from an I/O function is a silent failure.
- **C02 low** `engine/hcMenu.h:691` hcMenu — 1 class-type parameter(s) passed by value (hcMenu(std::unique_ptr<hcMenuEntry> menuRoot)): `const T&` unless the function stores/moves it (verify: enums are fine by value).
- **C02 low** `engine/hcMenu.h:733` hcMenu2D — 2 class-type parameter(s) passed by value (hcMenu2D(std::unique_ptr<hcMenuEntry> menuRoot), draw(GLuint programID)): `const T&` unless the function stores/moves it (verify: enums are fine by value).

## Cleanup (8)
- **L11 low** `engine/hcMenu.cpp:140` hcMenuPayload::clickHitPayload — 2 bool parameters (clickHitVerticalScrollbar, clickHitHorizontalScrollbar): call sites read `f(true, false)`; an enum class per flag.
- **L11 low** `engine/hcMenu.cpp:462` hcCheckbox::hcCheckbox — 2 bool parameters (flag, isActive): call sites read `f(true, false)`; an enum class per flag.
- **L09 low** `engine/hcMenu.cpp:1162` hcTable::hasToBeRedrawn — 158-line function.
- **L11 low** `engine/hcMenu.cpp:1347` hcTable::clickHitPayload — 2 bool parameters (clickHitVerticalScrollbar, clickHitHorizontalScrollbar): call sites read `f(true, false)`; an enum class per flag.
- **L11 low** `engine/hcMenu.h:131` hcMenuPayload::clickHitPayload — 2 bool parameters (clickHitVerticalScrollbar, clickHitHorizontalScrollbar).
- **L11 low** `engine/hcMenu.h:405` hcCheckbox::hcCheckbox — 2 bool parameters (flag, isActive).
- **L11 low** `engine/hcMenu.h:663` hcTable::clickHitPayload — 2 bool parameters (clickHitVerticalScrollbar, clickHitHorizontalScrollbar).
- **L01 info** `engine/hcMenu.cpp:13` hcMenu.cpp — `using namespace std` at file scope in a source file (acceptable; keep it out of headers).

## Documentation (4)
- **D02 low** `engine/hcMenu.h:260` hcMenuLabel — 1 non-public member(s) undocumented.
- **D02 low** `engine/hcMenu.h:675` hcTable — 1 non-public member(s) undocumented.
- **D03 low** `engine/hcMenu.h:692` hcMenu — hcMenu: \param names ['menuRoot'] vs signature ['other'].
- **D02 low** `engine/hcMenu.h:758` hcMenu2D — 6 non-public member(s) undocumented.

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
