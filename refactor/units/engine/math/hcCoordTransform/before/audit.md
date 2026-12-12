# Audit: engine/math/hcCoordTransform.h + engine/math/hcCoordTransform.cpp

Score **5** (high 0 · medium 2 · low 1 · info 1) · classes: none · public API documented 0% (0/0) · tests: tests/test_hcCoordTransform.cpp:20

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `NULL` · indent `mixed` · float alias `hcFloat` · errors `mixed (18 throw, 553 error returns)`

## Memory (1)
- **M05 medium** `engine/math/hcCoordTransform.cpp:76` hcCoordTransform.cpp — 10 C-style cast(s) (L76, L321, L323, L349 … (+6)): static_cast / narrowing made visible; a cast in numeric code often hides a type choice. *(verify)*

## Cleanup (2)
- **L02 low** `engine/math/hcCoordTransform.h:1` hcCoordTransform.h — include guard `COORDTRANSFORM_H` does not contain the file name `hcCoordTransform`: collisions are silent.
- **L01 info** `engine/math/hcCoordTransform.cpp:13` hcCoordTransform.cpp — `using namespace std` at file scope in a source file (acceptable; keep it out of headers).

## Documentation (1)
- **D04 medium** `engine/math/hcCoordTransform.h:1` hcCoordTransform.h — no `\file` block although the header declares 35 free function(s) (eclipticObliquityOfDate, hcTFcelCoords, convDeg2HMS, equ2Eclip_s, eclip2Equ_s): without it Doxygen documents none of the file's free functions.

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
