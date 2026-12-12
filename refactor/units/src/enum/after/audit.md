# Audit: src/enum.h

Score **7** (high 0 · medium 0 · low 7 · info 0) · classes: none · public API documented 0% (0/0) · tests: tests/test_enum.cpp:10

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `mixed` · indent `mixed` · float alias `hcFloat` · errors `mixed (27 throw, 663 error returns)`

## Cleanup (7)
- **L07 low** `src/enum.h:21` enum.h — unscoped enum: enumerators leak into the enclosing scope and convert to int silently; `enum class`.
- **L07 low** `src/enum.h:31` enum.h — unscoped enum: enumerators leak into the enclosing scope and convert to int silently; `enum class`.
- **L07 low** `src/enum.h:39` enum.h — unscoped enum: enumerators leak into the enclosing scope and convert to int silently; `enum class`.
- **L07 low** `src/enum.h:46` enum.h — unscoped enum: enumerators leak into the enclosing scope and convert to int silently; `enum class`.
- **L07 low** `src/enum.h:54` enum.h — unscoped enum: enumerators leak into the enclosing scope and convert to int silently; `enum class`.
- **L07 low** `src/enum.h:67` enum.h — unscoped enum: enumerators leak into the enclosing scope and convert to int silently; `enum class`.
- **L07 low** `src/enum.h:87` enum.h — unscoped enum: enumerators leak into the enclosing scope and convert to int silently; `enum class`.

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
