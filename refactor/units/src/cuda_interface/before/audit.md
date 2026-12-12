# Audit: src/cuda_interface.h + src/cuda_interface.cu

Score **39** (high 1 · medium 16 · low 2 · info 1) · classes: none · public API documented 0% (0/0) · tests: none

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `mixed` · indent `mixed` · float alias `hcFloat` · errors `mixed (24 throw, 648 error returns)`

## Const-correctness (14)
- **C04 medium** `src/cuda_interface.cu:10` cuda_interface.cu — `#define MAX_NUM_BLOCK 10000;`: an untyped macro — `inline constexpr <type> MAX_NUM_BLOCK = 10000;;` (in a namespace, typed, scoped, debuggable).
- **C04 medium** `src/cuda_interface.h:16` cuda_interface.h — `#define MAX_TPB 1024`: an untyped macro — `inline constexpr <type> MAX_TPB = 1024;` (in a namespace, typed, scoped, debuggable).
- **C04 medium** `src/cuda_interface.h:17` cuda_interface.h — `#define MAX_BPSM 16`: an untyped macro — `inline constexpr <type> MAX_BPSM = 16;` (in a namespace, typed, scoped, debuggable).
- **C04 medium** `src/cuda_interface.h:18` cuda_interface.h — `#define NUM_BLOCKS_WITH_MAX_THREADS 2`: an untyped macro — `inline constexpr <type> NUM_BLOCKS_WITH_MAX_THREADS = 2;` (in a namespace, typed, scoped, debuggable).
- **C04 medium** `src/cuda_interface.h:20` cuda_interface.h — `#define MAX_TPB 1024`: an untyped macro — `inline constexpr <type> MAX_TPB = 1024;` (in a namespace, typed, scoped, debuggable).
- **C04 medium** `src/cuda_interface.h:21` cuda_interface.h — `#define MAX_BPSM 8`: an untyped macro — `inline constexpr <type> MAX_BPSM = 8;` (in a namespace, typed, scoped, debuggable).
- **C04 medium** `src/cuda_interface.h:22` cuda_interface.h — `#define NUM_BLOCKS_WITH_MAX_THREADS 1`: an untyped macro — `inline constexpr <type> NUM_BLOCKS_WITH_MAX_THREADS = 1;` (in a namespace, typed, scoped, debuggable).
- **C04 medium** `src/cuda_interface.h:24` cuda_interface.h — `#define MAX_TPB 512`: an untyped macro — `inline constexpr <type> MAX_TPB = 512;` (in a namespace, typed, scoped, debuggable).
- **C04 medium** `src/cuda_interface.h:25` cuda_interface.h — `#define MAX_BPSM 8`: an untyped macro — `inline constexpr <type> MAX_BPSM = 8;` (in a namespace, typed, scoped, debuggable).
- **C04 medium** `src/cuda_interface.h:26` cuda_interface.h — `#define NUM_BLOCKS_WITH_MAX_THREADS 2`: an untyped macro — `inline constexpr <type> NUM_BLOCKS_WITH_MAX_THREADS = 2;` (in a namespace, typed, scoped, debuggable).
- **C04 medium** `src/cuda_interface.h:29` cuda_interface.h — `#define MAX_TPB 256`: an untyped macro — `inline constexpr <type> MAX_TPB = 256;` (in a namespace, typed, scoped, debuggable).
- **C04 medium** `src/cuda_interface.h:30` cuda_interface.h — `#define MAX_BPSM 1`: an untyped macro — `inline constexpr <type> MAX_BPSM = 1;` (in a namespace, typed, scoped, debuggable).
- **C04 medium** `src/cuda_interface.h:31` cuda_interface.h — `#define NUM_BLOCKS_WITH_MAX_THREADS 1`: an untyped macro — `inline constexpr <type> NUM_BLOCKS_WITH_MAX_THREADS = 1;` (in a namespace, typed, scoped, debuggable).
- **C04 medium** `src/cuda_interface.h:35` cuda_interface.h — `#define MAX_NUM_BLOCK 10000;`: an untyped macro — `inline constexpr <type> MAX_NUM_BLOCK = 10000;;` (in a namespace, typed, scoped, debuggable).

## Cleanup (4)
- **L13 medium** `src/cuda_interface.cu:20` cuda_interface.cu — exit() inside library code: return an error / throw so callers (and tests) can react (2, L20, L30).
- **L03 low** `src/cuda_interface.cu:6` cuda_interface.cu — 1 C / quoted standard header include(s) (L6): `<cstdio>`, `<cmath>` … in angle brackets.
- **L04 low** `src/cuda_interface.cu:18` cuda_interface.cu — 2 write(s) to std streams outside dump/print functions (L18, L29): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L01 info** `src/cuda_interface.cu:8` cuda_interface.cu — `using namespace std` at file scope in a source file (acceptable; keep it out of headers).

## Documentation (1)
- **D04 medium** `src/cuda_interface.h:1` cuda_interface.h — no `\file` block although the header declares 3 free function(s) (checkCUDAerror, checkCUDAerror, isInside_elliptic): without it Doxygen documents none of the file's free functions.

## Tests (1)
- **T01 high** `src/cuda_interface.h:1` src/cuda_interface.h — no test file references this file (project test framework: gtest; installed: gtest, gtest_main, boost).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
