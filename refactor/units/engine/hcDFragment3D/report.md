# Refactored: engine/hcDFragment3D

## engine/hcDFragment3D — before → after

| | before | after |
| --- | ---: | ---: |
| audit score | 160 | 15 |
| high / medium / low | 0 / 57 / 46 | 0 / 3 / 9 |
| public members documented | 28 / 96 | 45 / 45 |
| compiler warnings (target files) | 120 | 0 |
| compiler warnings (other headers) | 0 | 0 |
| clang-tidy diagnostics | 741 | 88 |
| doxygen warnings | 90 | 2 |
| tests referencing the unit | 1 | 2 |

before: 2026-09-29T15:51:59 @ 129fcee
after: 2026-09-29T17:57:12 @ 4329957 (dirty tree: 4 files)

### Audit findings by id

| id | before | after |
| --- | ---: | ---: |
| C01 | 8 | 0 |
| C02 | 1 | 0 |
| D01 | 14 | 0 |
| D04 | 1 | 0 |
| L01 | 1 | 0 |
| L04 | 1 | 0 |
| L05 | 6 | 0 |
| L06 | 7 | 0 |
| L13 | 1 | 0 |
| M02 | 1 | 1 |
| M08 | 3 | 2 |
| S01 | 24 | 0 |
| S02 | 10 | 0 |
| S06 | 3 | 1 |
| S07 | 10 | 2 |
| S08 | 6 | 0 |
| S09 | 7 | 6 |

### Compiler warnings in the target files: 30 fixed, 0 new, 0 unchanged

**fixed**
- `engine/hcDFragment3D.cpp:44` declaration of ‘numIndices’ shadows a member of ‘hcDFragment3D’ [-Wshadow]
- `engine/hcDFragment3D.cpp:44` declaration of ‘numVertices’ shadows a member of ‘hcDFragment3D’ [-Wshadow]
- `engine/hcDFragment3D.cpp:51` use of old-style cast to ‘long unsigned int’ [-Wold-style-cast]
- `engine/hcDFragment3D.cpp:87` declaration of ‘sideLength’ shadows a member of ‘hcDCubeSimple3D’ [-Wshadow]
- `engine/hcDFragment3D.cpp:201` declaration of ‘sideLength’ shadows a member of ‘hcDCube3D’ [-Wshadow]
- `engine/hcDFragment3D.cpp:1657` conversion from ‘double’ to ‘float’ changes value from ‘1.0e-4’ to ‘9.99999975e-5f’ [-Wfloat-conversion]
- `engine/hcDFragment3D.cpp:439` declaration of ‘radius’ shadows a member of ‘hcDSphere3D’ [-Wshadow]
- `engine/hcDFragment3D.cpp:439` declaration of ‘pos’ shadows a member of ‘hcDSphere3D’ [-Wshadow]
- `engine/hcDFragment3D.cpp:439` declaration of ‘los’ shadows a member of ‘hcDSphere3D’ [-Wshadow]
- `engine/hcDFragment3D.cpp:847` conversion from ‘double’ to ‘float’ may change value [-Wfloat-conversion]
- `engine/hcDFragment3D.cpp:572` conversion from ‘uint’ {aka ‘unsigned int’} to ‘float’ may change value [-Wconversion]
- `engine/hcDFragment3D.cpp:706` declaration of ‘los’ shadows a member of ‘hcDCylinder3D’ [-Wshadow]
- `engine/hcDFragment3D.cpp:741` declaration of ‘height’ shadows a member of ‘hcDCylinder3D’ [-Wshadow]
- `engine/hcDFragment3D.cpp:741` declaration of ‘radius’ shadows a member of ‘hcDCylinder3D’ [-Wshadow]
- `engine/hcDFragment3D.cpp:688` base ‘hcDFragment3D’ will be initialized after [-Wreorder]
- `engine/hcDFragment3D.cpp:688`   base ‘hcCylinder’ [-Wreorder]
- `engine/hcDFragment3D.cpp:853`   when initialized here [-Wreorder]
- `engine/hcDFragment3D.cpp:855` base ‘hcDCylinder3D’ will be initialized after [-Wreorder]
- `engine/hcDFragment3D.cpp:855`   base ‘Vec3D’ [-Wreorder]
- `engine/hcDFragment3D.cpp:995` declaration of ‘numIndices’ shadows a member of ‘hcDProjected4DObject’ [-Wshadow]
- `engine/hcDFragment3D.cpp:995` declaration of ‘numVertices’ shadows a member of ‘hcDProjected4DObject’ [-Wshadow]
- `engine/hcDFragment3D.cpp:1018` useless cast to type ‘class VecVertexData4D*’ [-Wuseless-cast]
- `engine/hcDFragment3D.cpp:1022` use of old-style cast to ‘class MatrixNxN<5, float>’ [-Wold-style-cast]
- `engine/hcDFragment3D.cpp:1105` declaration of ‘depth’ shadows a member of ‘hcDOrthotope3D’ [-Wshadow]
- `engine/hcDFragment3D.cpp:1105` declaration of ‘height’ shadows a member of ‘hcDOrthotope3D’ [-Wshadow]
- `engine/hcDFragment3D.cpp:1105` declaration of ‘width’ shadows a member of ‘hcDOrthotope3D’ [-Wshadow]
- `engine/hcDFragment3D.cpp:1401` declaration of ‘lambda_f’ shadows a member of ‘hcDLineSeg3D’ [-Wshadow]
- `engine/hcDFragment3D.cpp:1401` declaration of ‘lambda_i’ shadows a member of ‘hcDLineSeg3D’ [-Wshadow]
- `engine/hcDFragment3D.cpp:1521` unused parameter ‘color’ [-Wunused-parameter]
- `engine/hcDFragment3D.cpp:1654` declaration of ‘normal’ shadows a member of ‘hcDPlane3D’ [-Wshadow]

### clang-tidy by check

| check | before | after |
| --- | ---: | ---: |
| cppcoreguidelines-avoid-magic-numbers | 545 | 61 |
| cppcoreguidelines-owning-memory | 20 | 18 |
| misc-const-correctness | 26 | 7 |
| cppcoreguidelines-narrowing-conversions | 29 | 0 |
| modernize-use-equals-default | 20 | 0 |
| cppcoreguidelines-explicit-virtual-functions,modernize-use-override | 13 | 0 |
| cppcoreguidelines-special-member-functions | 12 | 0 |
| cppcoreguidelines-init-variables | 12 | 0 |
| google-explicit-constructor | 10 | 0 |
| modernize-use-auto | 9 | 0 |
| bugprone-implicit-widening-of-multiplication-result | 8 | 0 |
| bugprone-derived-method-shadowing-base-method | 7 | 1 |
| cppcoreguidelines-prefer-member-initializer | 8 | 0 |
| cppcoreguidelines-pro-type-member-init | 7 | 0 |
| readability-inconsistent-declaration-parameter-name | 3 | 0 |
| readability-convert-member-functions-to-static | 3 | 0 |
| cppcoreguidelines-slicing | 2 | 0 |
| modernize-pass-by-value | 0 | 1 |
| google-build-using-namespace | 1 | 0 |
| clang-analyzer-optin.cplusplus.VirtualCall | 1 | 0 |
| cert-err33-c | 1 | 0 |
| cppcoreguidelines-pro-type-cstyle-cast | 1 | 0 |
| misc-unused-parameters | 1 | 0 |
| clang-analyzer-security.ArrayBound | 1 | 0 |
| readability-make-member-function-const | 1 | 0 |

### doxygen by category

| category | before | after |
| --- | ---: | ---: |
| config | 2 | 2 |
| incomplete | 22 | 0 |
| other | 3 | 0 |
| undocumented | 63 | 0 |

## What changed, by pass

Twelve classes: `hcDFragment3D`, the base, and eleven shapes — the n-cube's cube, a sphere, a cube of six faces, a
cylinder, a vector, a line segment, a line strip, a point cloud, a cuboid, a plane, and a 4D fragment's projection
into 3D. All live: the spheres draw planets, spacecraft, the sun and the field views; the line strips trajectories,
orbits and field lines (`hcDTrajectory` and `Magline3D` derive from it); scene 1 (`test3Dapp`) shows every shape,
the tesseract, the penteract and the wall of turning cubes, whose 16 projections update every frame.

- **Fixes, before the passes** — B3D1–B3D7 as decided at the gate, each with its test shown failing first: the
  simple cube's copies (`e5f1d6c`), the plane's self-calling assignment (`effced3`, exit 139 before),
  `setTextureScale` uploading (`16dcba7`), the line strip's `setColor` stub and its leak without positions
  (`6ba1999`, LeakSanitizer before), sphere and cube centred where asked (`f6b4395`), the plane across its normal
  (`0b718cf`), a cylinder of 3 sides at least (`e6cfa87`, ASan heap-buffer-overflow before; the failing run with
  2 sides only — 1 and 0 would have asked for 16–24 GB). **B3D8**, found while defining the parked members: an
  empty 4D fragment made the projection from unset out-parameters (`46d7333`, 982 million vertices asked for in
  the failing run, under a 4 GB limit).
- **Parked, defined** — `hcDCubeSimple3D::set`, `hcDPlane3D::set` remake the shape; the parameterless
  `hcDProjected4DObject::get3DprojArraysFrom4DFrag()` projects again in place (`3131c90`).
- **A structure** — rule of zero for all twelve: 36 forwarding copy constructors, assignments and empty destructors
  gone, so copies and `noexcept` moves are generated. `hcDFragment3D` inherits hcDFragmentND's (vertices, indices)
  constructor, and its default is empty, as hcDFragment2D's. Constructors construct: bases and members in the
  initializer list, defaults on the members, a private `makeMesh()` where `init()` was public and called by nobody
  else. The line segment's two constructors one, its lambdas private; the plane's `init` is its `set()`; the
  projection's exiting default constructor gone; the vector builds its cylinder once, not twice. `explicit`
  everywhere one value would convert; `dump()` virtual in the base, `const override` in the shapes (`a3434b0`).
- **B memory** — `hcDProjected4DObject::update` projects into its own arrays and rewrites its buffers with
  `glBufferSubData`, instead of new arrays and new GL objects every frame; the array-making overload, whose
  out-parameters an empty original left unset, gone. The orthotope's 174-line table was the cube's, value for
  value. The array makers file-local; the nine arrays `hcDFragment3D::init` allocated only for
  `createFragmentByArrayTF` to free at once, gone; the simple cube's corners on the stack (`1ab589c`). Then every
  mesh pinned bit for bit (`4079174`).
- **C const** — 63 → 0 warnings (120 before the fixes): float literals, the sphere's and cylinder's angles rounded
  to float visibly, parameters no longer shadowing, the casts; the vector's width and the plane's thickness
  named `constexpr`; 23 locals const (`d117c18`).
- **D cleanup** — seven unreachable `printf` + `exit(1)`; four errors through `PRINTERR`; the projection's
  "...done" on stdout for every object; the three stub dumps; 8 blocks of commented-out physics and debug code;
  the face normals the simple cube and the projection computed in the same 25 lines, `setFaceNormals()`; the
  cube's 150 lines of setters a table; `setTextureScale`'s 12 lines four corners; assimp, `<iostream>` and
  `using namespace std` out. 1309 → 1114 lines (`b8ee00e`).
- **E docs** — `\file`, every class (its mesh, draw options, transformation, public data, what remakes it),
  every member and parameter (`c201d92`). doxygen 90 → 0.
- **F tests** — moves take the mesh and the GL objects; every default made; the sized base constructor; the
  texture scale's twelve vertices; the cylinder's `scale`; the new dumps; `static_assert`s for `explicit`, copies,
  nothrow moves and the virtual destructor (`c513290`). 30 tests.
- **residue** — from the after-snapshot: the perspective's matrix by reference, not sliced into a copy; the buffer
  sizes in `size_t`; `auto` for `new`; `update()` not virtual — nothing overrides it; `CubeVertex` documented
  (`4329957`).

## API changes and the call sites updated

No file outside the pair needed a change.
- Kept public because callers outside remake the shape with them: `hcDSphere3D::init` (`application.cpp:672`),
  `hcDLineStrip3D::init` (`pfss.cpp:1349`, `hcDTrajectory`, `Magline3D`), `hcDPointCloud3D::init`
  (`application.cpp:701`). The other makers' `init` private as `makeMesh()` — no caller outside;
  `hcDCylinder3D`'s and `hcDOrthotope3D`'s protected, for the vector and the plane.
- Gone, no caller: `hcDFragment3D::init` (the base's is inherited), `hcDLineStrip3D::setColor` (B3D4: the
  base's is visible), `hcDProjected4DObject`'s default constructor and array-making
  `get3DprojArraysFrom4DFrag`, `hcDPlane3D::init`, the four table makers in the header.
- `hcDLineSeg3D`'s lambdas private — no reader outside. `hcDProjected4DObject::update` not virtual.
- One-value constructors `explicit`: every construction site outside (`application`, `hcSSObjects`,
  `hcSpacecraft`, `flares`, `pfss`, `interpMagField`, `sourceSurfShape`) constructs directly.

## Behaviour changes (each one deliberate)

- B3D1–B3D8 and the three defined members, as decided (B3D8 without a gate: undefined behaviour, no caller).
- `hcDFragment3D`'s default is empty instead of one zero vertex and one index, not uploaded: an empty point cloud
  has no vertices now. Every maker replaced them.
- `hcDProjected4DObject::update` no longer resets the projection's `TFfrag` and texture slot every frame — nothing
  sets them; its GL objects stay the same.
- Errors on stderr through `PRINTERR`, not stdout (the empty point cloud, the empty projection, the cuboid without
  vertices); no "...done" per projection.
- The vector's cylinder records its height as the length rounded to float, as its transformation always had it.
- `hcDFragment3D::dump()` prints its address with `%p`.

## Deliberately left, with reason

- **The cuboid's and the plane's colour** — their vertices carry colour 0 and they are drawn in it: transparent
  black. Found in pass E, in BUGS.md: which colour is a decision.
- **The homogeneous scale and the scene's order** — `instance * TFfrag * model` multiplies a model translation by
  a sphere's or cube's size. Latent; BUGS.md, for hcScene3D / hcDObject3D.
- **The per-vertex cost of the projections** — 1 µs a vertex at `-O0`, three `MatrixNxN · Vec` products: in
  hcMatrix, not here (NOTES.md). Combining the three matrices once a frame would be faster, not bit for bit.
- **M02 / owning-memory 18** — the makers' `new[]` arrays for `createFragmentByArrayTF`: the storage decision.
- **M08** — `init(uint, const Vec3D *)` of the line strip and the point cloud: `std::span` changes every caller's
  call; with the storage.
- **S07** — the line strip's and the point cloud's public `init()`: callers remake with it.
- **S09** — public sizes (`sideLength`, `los`, `width`/`height`/`depth`, `original`, `camera`): each class doc
  says they are as made and what remakes the shape; `original` and `camera` scene 1 sets every frame.
- **modernize-pass-by-value** — the projection's constructor copies a `const hcDFragment4D &`: by value is a
  parameter-type change for every caller.
- **avoid-magic-numbers 61** — the shapes' colours, counts and tables. **const-correctness 7** — `mess` inside
  `PRINTERR` (hcTools). **derived-method-shadowing 1** — the base's `dump()` prints its name, then hcDFragmentND's.

## Verification

- full build: `make -j16 all test`, 0 errors; the pair at 0 warnings with the project's flags and the strict set.
- tests: `make check` — 49 of 49 binaries passed; `test_hcDFragment3D` 30/30.
- sanitizers: `make check-asan` — 49 of 49 passed, no AddressSanitizer, LeakSanitizer or UBSan report
  (`test_hcDFragment3D_asan` 31/31, the leak test included).
- bit for bit: nine meshes' vertices, two meshes' indices and two transformations checksummed after pass B; the
  same checksums built against the tree before pass A (`46d7333`) — passes A–F and the residue changed no vertex.
- frame time: no final A/B for the unit — the user decided mid-verification that frame time is measured after
  completed levels only, and the A/B then running was stopped. Pass B's, scene 1 against `129fcee` on llvmpipe
  (60 s runs, medians): 724 and 716 fps before, 743 and 735 after — 2.6 %, 0.036 ms a frame. Found afterwards: two
  hyperpac processes of mine, orphaned by earlier runs (`cd … && ./hyperpac &` left `$!` the subshell's), had been
  running at 54 % and 106 % CPU; one ran through that A/B, on both sides alike. Timed alone in a throwaway test:
  a tesseract's update 18.6 µs, 16.9 of them projecting; the wall, tesseract and penteract 0.82 ms a frame.
- seen: scene 1 rendered headless (llvmpipe, the shim's frame read back): the wall, the tesseract, the penteract
  and the shapes as before; with the camera turned to x = 3 in a scratch copy, nothing where the cuboid and the
  tilted plane are — the colour-0 finding (BUGS.md).
- doxygen: 0 (the two left are the Doxyfile's config notices).

## Commits

- tests `f0d49aa` · fixes B3D1 `e5f1d6c` · B3D2 `effced3` · B3D3 `16dcba7` · B3D4 `6ba1999` · B3D5 `f6b4395` ·
  B3D6 `0b718cf` · B3D7 `e6cfa87` · parked `3131c90` · B3D8 `46d7333`
- passes: A `a3434b0` · B `1ab589c` · pin `4079174` · C `d117c18` · D `b8ee00e` · E `c201d92` · F `c513290` ·
  residue `4329957`
