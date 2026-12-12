# Audit: src/cuda_grids.cu

Score **2** (high 0 · medium 0 · low 2 · info 0) · classes: DeviceBlocks · public API documented 100% (3/3) · tests: tests/test_grids.cpp:47

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `mixed` · indent `mixed` · float alias `hcFloat` · errors `mixed (27 throw, 662 error returns)`

## Memory (1)
- **M09 low** `src/cuda_grids.cu:44` cuda_grids.cu — 1 byte-reinterpreting cast(s) for binary I/O (L44): static_assert(std::is_trivially_copyable_v<T>), document the on-disk format and endianness, and version it.

## Cleanup (1)
- **L04 low** `src/cuda_grids.cu:26` cuda_grids.cu — 1 write(s) to std streams outside dump/print functions (L26): route errors through one logging function or return/throw them; library code should not decide where messages go.

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
