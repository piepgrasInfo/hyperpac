# Refactoring plan: engine/hcEngine

Files: `engine/hcEngine.h`, `engine/hcEngine.cpp`. Classes: hcEngine.
Snapshot `before` taken 2026-10-02T17:04:57 @ 90f5972.

| | before |
| --- | ---: |
| audit score (high / medium / low) | 33 (1 / 7 / 14) |
| public members documented | 0 / 15 |
| compiler warnings in the target files | 13 |
| clang-tidy diagnostics | 29 |
| doxygen warnings | 16 |
| tests referencing the unit | none |

Call sites: main.cpp only. Its global `hcEngine hyperpac(1024, 1024, "../")` starts GLFW, opens the window and
loads GLEW before main() runs. negotiator's `windowWidth`, `windowHeight` and `aspectRatio` are references into it.
main() reads `path` for the data and shaders, and hands `window` to drawFunc(). The tests do not link main.o and
have no engine (tests/support/globals.cpp).

## Findings that decide the plan

- **HE1, the path is its own format string:** `sprintf(this->path, path)` into `char path[1000]`. A `%` in the path
  reads arguments that are not there, and a longer path overflows.
- **HE2, a window not made is asked its size:** `glfwGetWindowSize(window, …)` comes before the `window == NULL`
  check. A failed glfwCreateWindow() is a null dereference (GLFW's asserts are off in release builds) instead of
  the report two lines further down.
- **HE3, a failed start goes unnoticed:** the constructor ignores ignite()'s result, and main() hands a null window
  to drawFunc(). The failures are no GLFW, no path, no window, no GLEW. The end of ignite() calls `exit(1)` for a GL
  error instead of returning false.
- **Parked:**
  - `shutOff()` does nothing but print "Dont know what to do! Just ignore this switch!"; nothing calls it;
  - a commented-out block lists the monitors.
- **The copies and the default constructor** print and `exit(1)`; nothing uses them.
- **Left as it is, documented:** a window not of the size asked is moved to (1080, 1000) and sized again. That is the
  author's monitor layout ("TODO this is an ugly hack"), harmless elsewhere.
- **Not destroyed:** the window lives until the process ends. A destructor destroying it would run among the static
  destructors, and could take the GL context from under others that still hold GL objects. Deferred.
- **The rest** (`before/audit.md`, 13 warnings): `initNULL`/`clear`, unused `vidMode`/`primaryMonitor`, `printf`,
  `NULL`, docs 0/15.

## Decided at the gate (2026-10-02)

- **HE1, HE2: fixed.**
- **HE3: main() reports and exits.** ignite() returns false for the closing GL error too; the engine records whether
  it started (`ignited()`), and main() returns 1 with the reason before drawing.
- **Parked parts go:** `shutOff()` and the commented-out monitor listing.
- **The copies and the default constructor: deleted**, with the moves.

## Plan

| # | Findings | Change | Behaviour | API / call sites | Pass |
| --- | --- | --- | --- | --- | --- |
| 1 | T | tests/test_hcEngine.cpp: an engine on GLFW's null platform with EGL, glewInit's "no GLX display" accepted through a seam | — | — | tests |
| 2 | HE1, HE2, HE3 | as decided, each its own commit | changed, as decided | main.cpp for HE3 | fixes |
| 3 | S01, L13 | as decided for the copies and the default constructor | — | 0 call sites | A |
| 4 | S07, S08 | default member initializers; `initNULL`/`clear` gone | preserved | 0 call sites | A |
| 5 | M07 | `path` a `std::string` | preserved | main.cpp streams it as before | B |
| 6 | C | const, `[[nodiscard]]` | preserved | — | C |
| 7 | L04, L05, L06 | PRINTERR; the unused locals; the parked parts as decided | messages to stderr | — | D |
| 8 | D | `\file`, the class, every member; the `\mainpage` kept | — | — | E |
| 9 | T | the contract | — | — | F |

## Questions for the user

- Asked and answered at the gate, above.
