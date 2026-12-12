# Audit: engine/input.h + engine/input.cpp

Score **4** (high 0 · medium 1 · low 2 · info 0) · classes: InputEvent, InputQueue, KeyBindings, Binding · public API documented 100% (25/25) · tests: tests/test_applicationManager.cpp:31, tests/test_drawfunc.cpp:63, tests/test_hcStarSystem.cpp:39, tests/test_input.cpp:10, tests/test_visMagfield.cpp:50

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `nullptr` · indent `mixed` · float alias `hcFloat` · errors `mixed (31 throw, 726 error returns)`

## Const-correctness (3)
- **C01 medium** `engine/input.h:95` InputQueue — 1 member function(s) look const-correct but are not declared const (verify each): take (L95, body reads only).
- **C03 low** `engine/input.h:156` KeyBindings — 2 member function(s) use no instance state (onPress (L156), onPress (L164)): make them static or free functions (verify).
- **C02 low** `engine/input.h:156` KeyBindings — 6 class-type parameter(s) passed by value (onPress(std::string what), onPress(Action action), onPress(std::string what), onPress(EventAction action), onRelease(std::string what), onRelease(Action action)): `const T&` unless the function stores/moves it (verify: enums are fine by value).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
