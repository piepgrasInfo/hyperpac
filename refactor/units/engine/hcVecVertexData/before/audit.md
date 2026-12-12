# Audit: engine/hcVecVertexData.h + engine/hcVecVertexData.cpp

Score **35** (high 1 · medium 10 · low 10 · info 0) · classes: VecVertexData, VecVertexData2D, VecVertexData3D, VecVertexData4D · public API documented 22% (11/48) · tests: none

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `mixed` · indent `mixed` · float alias `hcFloat` · errors `mixed (24 throw, 605 error returns)`

## Structure (12)
- **S01 medium** `engine/hcVecVertexData.h:8` VecVertexData — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S01 medium** `engine/hcVecVertexData.h:46` VecVertexData2D — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S01 medium** `engine/hcVecVertexData.h:81` VecVertexData3D — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S01 medium** `engine/hcVecVertexData.h:108` VecVertexData4D — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S01 low** `engine/hcVecVertexData.h:14` VecVertexData — empty user-provided destructor: it suppresses implicit move operations — `= default` or remove it.
- **S06 low** `engine/hcVecVertexData.h:18` VecVertexData — 6 virtual function(s) in a derived class without `override` (setPos, setTex, setTex, setTex, setColor, setColor): verify which ones override a base member and mark them.
- **S01 low** `engine/hcVecVertexData.h:52` VecVertexData2D — empty user-provided destructor: it suppresses implicit move operations — `= default` or remove it.
- **S06 low** `engine/hcVecVertexData.h:58` VecVertexData2D — 6 virtual function(s) in a derived class without `override` (setPos, setTex, setTex, setTex, setColor, setColor): verify which ones override a base member and mark them.
- **S01 low** `engine/hcVecVertexData.h:86` VecVertexData3D — empty user-provided destructor: it suppresses implicit move operations — `= default` or remove it.
- **S06 low** `engine/hcVecVertexData.h:91` VecVertexData3D — 6 virtual function(s) in a derived class without `override` (setPos, setTex, setTex, setTex, setColor, setColor): verify which ones override a base member and mark them.
- **S01 low** `engine/hcVecVertexData.h:113` VecVertexData4D — empty user-provided destructor: it suppresses implicit move operations — `= default` or remove it.
- **S06 low** `engine/hcVecVertexData.h:118` VecVertexData4D — 6 virtual function(s) in a derived class without `override` (setPos, setTex, setTex, setTex, setColor, setColor): verify which ones override a base member and mark them.

## Cleanup (1)
- **L02 low** `engine/hcVecVertexData.h:1` hcVecVertexData.h — include guard `HCVECVERTAXDATA_H` does not contain the file name `hcVecVertexData`: collisions are silent.

## Documentation (7)
- **D01 medium** `engine/hcVecVertexData.h:8` VecVertexData — class VecVertexData has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `engine/hcVecVertexData.h:12` VecVertexData — 10/10 public members undocumented: VecVertexData (L12), VecVertexData (L13), ~VecVertexData (L14), operator= (L16), setPos (L18), setTex (L19), setTex (L20), setTex (L21), setColor (L22), setColor (L23).
- **D01 medium** `engine/hcVecVertexData.h:46` VecVertexData2D — class VecVertexData2D has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `engine/hcVecVertexData.h:54` VecVertexData2D — 8/12 public members undocumented: operator= (L54), setPos (L57), setPos (L58), setTex (L59), setTex (L60), setTex (L61), setColor (L62), setColor (L63).
- **D01 medium** `engine/hcVecVertexData.h:88` VecVertexData3D — 11/15 public members undocumented: operator= (L88), setPos (L91), setTex (L93), setTex (L94), setTex (L95), setNorm (L96), setNorm (L97), setNorm (L98), setColor (L99), setColor (L100), dump (L102).
- **D01 medium** `engine/hcVecVertexData.h:115` VecVertexData4D — 8/11 public members undocumented: operator= (L115), setPos (L117), setPos (L118), setTex (L119), setTex (L120), setTex (L121), setColor (L122), setColor (L123).
- **D04 low** `engine/hcVecVertexData.h:1` hcVecVertexData.h — no `\file` block: without it Doxygen documents none of the file's free functions.

## Tests (1)
- **T01 high** `engine/hcVecVertexData.h:1` VecVertexData, VecVertexData2D, VecVertexData3D, VecVertexData4D — no test file references VecVertexData, VecVertexData2D, VecVertexData3D, VecVertexData4D (project test framework: gtest; installed: gtest, gtest_main, boost).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
