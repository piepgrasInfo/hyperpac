# Refactoring plan: engine/hcDFragmentND

Files: `engine/hcDFragmentND.h`. Classes: hcDFragmentND.
Snapshot `before` taken 2026-09-28T23:53:41 @ 05107f0.

| | before |
| --- | ---: |
| audit score (high / medium / low) | 41 (2 / 6 / 19) |
| public members documented | 8 / 28 |
| compiler warnings in the target files | 30 |
| clang-tidy diagnostics | 51 |
| doxygen warnings | 29 |
| tests referencing the unit | none |

Call sites: every fragment class derives from it (`hcDFragment2D/3D/4D`); the fragment makers build vertex and
index arrays with `new[]` and hand them over through `createFragmentByArrayTF` (19 calls: hcDFragment2D/3D/4D,
hcDObject3D, `src/sourceSurfShape.cpp`); `hcDObject3D.cpp:443-491` and `hcDFragment3D.cpp:1018, 1332` read and write
`vbo_frag_data` / `ibo_frag_data` directly; the renderers bind `vao` and draw `numIndices` per frame. **No caller**:
`createFragment` (its only caller, `hcDObjectND::appendFragment(vertices, …)`, has none), `setColor`, `dump`.
`initGL`, `createVBOGPUdata`, `pushToGPU`, `removeFromGPU` are called only inside. Level 6.

## Findings that decide the plan

- **M01/M02 high** — confirmed: three owning raw arrays. `createFragmentByArrayTF` *adopts* the caller's `new[]`
  arrays of the dimension's own vertex type (`VecVertexData3D` …) through a base-type pointer and later frees them
  with `delete[]` of the base type: undefined behaviour whatever the types look like.
- **The GPU copy** — `vbo_GPU_data` is a second copy of every vertex, float by float (`createVBOGPUdata`). Since
  hcVecVertexData's pass A the vertices are trivially copyable and exactly their floats (static_asserted): an array
  of them *is* that float array.
- **The explicit instantiation definitions** at the end of the header (`template class hcDFragmentND<2, 5>;` …)
  make every includer compile every member of all three — the 2D/4D `createFragment` stubs among them, whose five
  unused parameters are **460 of the full build's 816 warnings** — and an explicit instantiation defined in many
  translation units breaks the one-definition rule (GCC tolerates it).
- **S01/S04/S07** — hand-written copies over the owning pointers, `initNULL`/`init`/`clear`; the GL objects (`vao`,
  `vbo`, `ibo`) are owned too: a copy of a fragment on the GPU makes its own (kept), a move should take them.
- **`numFloatsPerVertex`** is computed at run time from `dim` and always equals `vboDim`.
- **`removeFromGPU`** — the 2D and 3D specialisations are identical; 4D has none (it never gets GL objects).
- **FN1 — `setColor`** sets only `drawOptions.color` and re-uploads the vertices unchanged; the loop that would colour
  them is commented out (`// TODO template`), though its description says it colours every vertex. No caller.
- **L** — messages through `printf`/`std::cerr`; a stray `fflush(stdout)`; commented-out skeletal code; `<iostream>`
  included mid-file; `dump()` prints `this` through a cast to `long`.
- **Deferred, for the scene units** — `initGL<2, 5>` sets the global `glLineWidth` (the author's "does not belong
  here"): every 2D fragment made resets the line width for everything drawn after it. Changing it changes what is
  drawn; it belongs to the renderers' state handling.
- **T01** — no tests.

## Plan

| # | Findings | Change | Behaviour | API / call sites | Pass |
| --- | --- | --- | --- | --- | --- |
| 1 | T01 | tests in the headless GL context: fragments of 2D/3D/4D made from arrays, the buffers read back from the GPU, copies (own GL objects), clearing, `createFragment`, `setColor` | — | — | tests |
| 2 | FN1 | as decided | as decided | none: no caller | fix |
| 3 | M | FN2: the vertices as the dimension's own vertex type, freed with it (decision 1) | preserved | `createFragmentByArrayTF`'s vertex parameter; callers unchanged | fix |
| 3b | S | rule of five over the arrays and the GL objects, copy-and-swap, `noexcept` moves; default member initializers | preserved | none | A |
| 4 | — | the explicit instantiations out: 460 warnings, the ODR violation | preserved | — | A |
| 5 | — | `numFloatsPerVertex` a `static constexpr`; one `removeFromGPU` | preserved | none | A/C |
| 6 | C, L | const, `nullptr`, casts; `PRINTERR`; commented-out code; includes | preserved | — | C/D |
| 7 | D01 | `\file`, the class (ownership, GL, the per-dimension support), every member | — | — | E |
| 8 | — | contract tests | — | — | F |

Scene 2 before the unit: 158 fps (median; hcVecVertexData's A/B).

## Decisions (asked 2026-09-28, answered)

1. **Storage: the raw arrays stay, the storage redesign is open for a later pass** — only the faulty free is fixed
   (FN2): the vertices are held as the dimension's own vertex type (`VecVertexData3D *` …, still a raw array),
   `createFragmentByArrayTF` takes that type (its 19 callers pass it already), and adopted arrays are freed with the
   type they were made with. The GPU copy `vbo_GPU_data` stays. The proposal — vectors of the vertex type, no GPU
   copy — and why the copy is not needed are written up in `storage-proposal.pdf` beside this plan (two pages, as
   asked); BUGS.md lists the redesign as open.
2. **FN1: `setColor` colours every vertex**, as its description says — its own commit with its test.
3. **Parked: `createFragment` and `dump()` kept, refactored.**

## Risks

- Every fragment of the program is made through this class. The tests read the buffers back from the GPU; the
  full suite and scene 2 (built once at start, drawn every frame) run before and after.
