# Refactoring plan: src/interpMagField

Files: `src/interpMagField.h`, `src/interpMagField.cpp`. Classes: InterplanetaryMagField, TrackedMagline.
Snapshot `before` taken 2026-10-11T17:15:42 @ 8eead00.

| | before |
| --- | ---: |
| audit score (high / medium / low) | 61 (2 / 12 / 27) |
| public members documented | 29 / 77 |
| compiler warnings in the target files | 95 |
| clang-tidy diagnostics | 511 |
| doxygen warnings | 60 |
| tests referencing the unit | tests/test_hcStarSystem.cpp:14 |

Call sites (`usages.py`): 5 files. **Live:** starSystemApp (engine/application.h) holds the one
InterplanetaryMagField - scene 2: the Sun as HelioMagfield, Ulysses and its instruments, the flares, the overlay of
the source-surface and photosphere maps with backmapped points and labels, 22 keys. test_hcStarSystem tests its
keys. TrackedMagline: only the STEREO keys (C, V) make them, and the STEREO spacecraft are commented out.

## Findings that decide the plan

Read in full (1658 lines); a scratch probe (deleted) constructed one over memory filled with 0xAB.

- **IM1, uninitialised members** (`interpMagField.cpp:224-265`): initNULL sets neither ulysses2, ulysses3, ulysses4
  nor gridRadial; init() asks `ulysses2 != NULL` and update() reads gridRadial every frame. Both instances are
  function-local statics - zeroed storage - so it worked by luck: constructed over non-zero memory it segfaults
  right after making Ulysses (probe).
- **IM2, a tracked line that cannot be extracted** (`:112-130`): removeFromSolution returns before deleting the
  line or its scribbles when the inverse map does not hold it - both leak (reading).
- **IM3, clearing tracked lines hides the inverse map** (`:872-884`): each removal extracts the solution's inverse
  map from the Sun and never appends it back; only a new bundle's appendObjectsToScene() does (reading; reached only
  from the STEREO keys, whose spacecraft are commented out).
- **Parked:** the commented spacecraft (ulysses2-4, STEREO-A/B, SOHO, ACE, PSP, Voyagers) and their instruments,
  ACE's observation dump ending in exit(1), the EIT container, the label of the solution's ID,
  screenshotCompilation's solar-system views, X's batch jobs after its exit(1) (unreachable), Y's cover image
  (dereferences the active solution unchecked), the scribble copy in updateOverlay.
- **Keys X and Y** end the program with exit(1) after their job (as bindKeys documents).
- **Structure:** initNULL/clear/init (clear() only nulls: everything made with new is owned by the containers it
  was appended to, or leaked - to be traced); 40 public raw pointers; global colours and a global Fonthandler
  (static initialisation); `using namespace` std, boost and boost::filesystem together; printf, C casts, NULL;
  TrackedMagline's initNULL/init/clear and raw pointers. No class docs; no tests but the keys'.

## Plan

| # | Findings | Change | Behaviour | API / call sites | Pass |
| --- | --- | --- | --- | --- | --- |
| 1 | T01 | characterization: made as the program makes it; its overlay, labels and backmapped points; update with and without a solution; a tracked bundle | - | - | tests |
| 2 | IM1-IM3 | per the question | changed | - | fix |
| 3 | S07 | default member initialisers, initNULL/clear gone; ownership written down | preserved | - | A, B |
| 4 | - | const, PRINTERR, the namespaces, named casts, the parked code per the question | preserved | - | C, D |
| 5 | D01 | \file, both classes, every member | - | - | E |
| 6 | - | strict warnings (95), the contract | - | - | F |

## Answered at the gate (2026-10-11)

- IM1-IM3: **fix all three**. The parked code: **refactor**. Keys X and Y: **end cleanly** (the window asked to
  close, the destructors run).

- After it, asked: **IM4** - TrackedMagline had no destructor: deleted without removeFromSolution (the field's set
  at exit) it leaked its scribbles, and its line when never appended - fixed. **IM5** - Y dereferenced the active
  solution unchecked - fixed (reading only). And found on the way: the main loop never asked the window whether to
  close, so X and Y's clean end needed it to (engine/drawfunc.cpp, the window's close button ends the program now
  too); the first commit claimed the loop asked - amended before going on.

## Questions for the user (as asked)

- IM1-IM3: fix?
- The parked code: refactor or go?
- Keys X and Y: keep ending the program with exit(1), or end it cleanly?
