# Refactoring plan: engine/shaders

Files: `engine/shaders.h`, `engine/shaders.cpp`: one free function, `LoadShaders(vertex, fragment)` — read two GLSL
files, compile, link, return the program. Snapshot `before` taken 2026-09-28 @ d46caea. Level 5 (Rendering / GL).

| | before |
| --- | ---: |
| audit score (high / medium / low) | 10 (1 / 1 / 3) |
| public members documented | 0 / 0 (the function is documented) |
| compiler warnings in the target files | 3 |
| clang-tidy diagnostics | 14 |
| doxygen warnings | 2 (config) |
| tests referencing the unit | none |

Callers: `engine/drawfunc.cpp:71-75` (the five programs of the main loop), `main.cpp:628` (the overlay's). Needs a
GL context: tests use `tests/support/headlessGL.h` (EGL on GLFW's null platform; skipped where there is none).
The project's shaders are GLSL 3.30.

## Findings

- **T01 high** — no tests.
- Errors and progress go to `cout` and `printf` alike; `using namespace std` at file scope after C headers.

| id | where | what |
| --- | --- | --- |
| SH1 | `cpp:17-33` | when the vertex file cannot be opened, the function returns 0 — after creating both shader objects, which are never deleted. |
| SH2 | `cpp:35-42` | a fragment file that cannot be opened goes unnoticed: an empty fragment shader is compiled, the link fails, and a non-zero program is returned. |
| SH3 | `cpp:47-95` | the compile and link statuses are read and never checked: a shader that does not compile, or a program that does not link, still comes back as a program ID; the caller cannot tell. |

## Plan

| # | Change | Behaviour | Pass |
| --- | --- | --- | --- |
| 1 | tests in a headless GL context: a valid pair links; the project's five pairs and the overlay's link; a missing vertex file gives 0; SH1–SH3 skipped | — | tests |
| 2 | SH1–SH3 as decided | changed | fix |
| 3 | the two identical read-a-file blocks and the two compile-and-check blocks → file-local helpers; `nullptr`; casts | preserved | B/C |
| 4 | errors through `PRINTERR`; C headers → C++; `using namespace std` out | preserved | D |
| 5 | `\file`, the function's contract (0 on failure, the program otherwise) | — | E |

## Decisions (asked 2026-09-28, answered)

1. SH1–SH3 all fixed: every failure reports its reason through `PRINTERR`, deletes what was created and
   returns 0 — as the missing vertex file already returned.
