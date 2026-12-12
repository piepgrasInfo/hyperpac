# Audit: engine/hcEngine.h + engine/hcEngine.cpp

Score **3** (high 0 · medium 0 · low 3 · info 0) · classes: hcEngine · public API documented 100% (9/9) · tests: tests/test_hcEngine.cpp:12

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `mixed` · indent `mixed` · float alias `hcFloat` · errors `mixed (24 throw, 648 error returns)`

## Structure (1)
- **S09 low** `engine/hcEngine.h:30` hcEngine — 5 public data member(s) (path, window, windowWidth, windowHeight, aspectRatio) next to 3 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*

## Memory (1)
- **M09 low** `engine/hcEngine.cpp:98` hcEngine.cpp — 2 byte-reinterpreting cast(s) for binary I/O (L98, L121): static_assert(std::is_trivially_copyable_v<T>), document the on-disk format and endianness, and version it.

## Documentation (1)
- **D02 low** `engine/hcEngine.h:68` hcEngine — 1 non-public member(s) undocumented.

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
