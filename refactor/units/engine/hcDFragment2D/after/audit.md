# Audit: engine/hcDFragment2D.h + engine/hcDFragment2D.cpp

Score **3** (high 0 · medium 1 · low 1 · info 0) · classes: hcDFragment2D, hcDPoint2D, hcDLineSeg2D, hcDCircle2D, hcDRectangle2D, hcDFrame2D, hcDHypLineSeg2D · public API documented 100% (13/13) · tests: tests/test_hcDFragment2D.cpp:16

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `mixed` · indent `mixed` · float alias `hcFloat` · errors `mixed (26 throw, 607 error returns)`

## Structure (1)
- **S06 low** `engine/hcDFragment2D.h:38` hcDFragment2D — 1 virtual function(s) in a derived class without `override` (dump): verify which ones override a base member and mark them.

## Memory (1)
- **M02 medium** `engine/hcDFragment2D.cpp:96` hcDFragment2D.cpp — 14 `new` and 0 `delete` expression(s) (L96, L97, L147, L148, L191, L192 … (+8)): each is an ownership decision made by hand — std::vector / std::make_unique / std::array.

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
