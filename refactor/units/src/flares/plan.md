# Refactoring plan: src/flares

Files: `src/flares.h`, `src/flares.cpp`. Classes: Flare, FlareScribble, FlareContainer.
Snapshot `before` taken 2026-10-03T11:42:06 @ 0aea6f4.

| | before |
| --- | ---: |
| audit score (high / medium / low) | 60 (1 / 15 / 25) |
| public members documented | 23 / 36 |
| compiler warnings in the target files | 58 |
| clang-tidy diagnostics | 183 |
| doxygen warnings | 27 |
| tests referencing the unit | tests/test_flares.cpp:13 |

Call sites (`usages.py`): one file outside the unit, `src/interpMagField.{h,cpp}` (scene 2, the star system:
`engine/application.h:342`): the constructor at `:283`, `addFlare` at `:292`, `setVisible` (F3) at `:596`,
`determineVisibility` every frame at `:618`. And `tests/test_flares.cpp`. **Live code**, not parked: the star
system reads `data/goes-xrs-report_2014.txt` (three records) at every start.

## Findings that decide the plan

- **FL1, the flares stand at the wrong longitude** (`src/flares.cpp:370-371`, since the initial commit):
  `cyclicPhi(-merid + longi*deg2rad)` with `merid = timeStart.getCarringtonLongitude()`, which is in **degrees**
  (`engine/hcTime.h:318-319`, always was: `git show ea7e426:engine/hcTime.cpp`). Degrees are subtracted from
  radians, and with the sign reversed: a flare at Stonyhurst longitude W has Carrington longitude L0 + W
  (Thompson 2006, Phi_C = Phi_H + L0), and the Sun's object is drawn in Carrington longitude, as the field lines
  are (`src/DMagline.cpp:70`, the PFSS grid's phi). A probe with the three records:

  | record | L0 | W | drawn at | belongs at |
  | --- | ---: | ---: | ---: | ---: |
  | 2014-07-08 03:42 N15W32 | 225.99 | 32 | 43.58 | 257.99 |
  | 2014-07-08 08:52 S07W17 | 223.14 | 17 | 191.82 | 240.14 |
  | 2014-07-08 16:06 N11E57 | 219.15 | -57 | 346.36 | 162.15 |

  Fix: `cyclicPhi((merid + longi) * deg2rad)`. The latitude is right (tested).
- **FL2, a missing report leaves a placeholder sphere in the Sun** (`:189-193`, `:215-219`): the constructor
  hands its base a unit sphere so that it has an object, `init()` destroys it again - unless the file is missing:
  then `init()` returns first, the sphere stays appended to the Sun's compound, where the photosphere is, and the
  container is not taken into slot 20, so the caller owns it (`interpMagField.cpp:293` appends it anyway; the
  test's `new` would leak). Fix: reported, no flares, no sphere, taken over at slot 20 as always.
- **Two-phase, re-callable `init()`** (`:213`): public; a second call keeps the old flares in the set but makes
  a new object, so `posInObject` names other vectors. Called only by the constructor: folded into it.
- **The parked part, a feature commented out** (`:419-445`): `determineVisibility` runs every frame and computes
  each flare's fragment for nothing, its body - "TODO: uncomment this for flares to be visible" - commented out:
  a flare drawn while the scene's date is within it, and dotted onto the photosphere image (`Flare::initScribble`,
  `removeScribble`; both branches of the commented `if` show it - left mid-debugging). Today F3 shows all flares
  at once (`interpMagField.cpp:596`), whatever the date; EUV images, the same file's next feature, are shown only
  for the date's rotation (`:588`). **For the gate: refactor (finish) or go.**
- **FL3, latent, in the parked part** (`:115-120`): `initScribble` deletes the scribble when the image refuses
  it but keeps the pointer, which `removeScribble` then hands back to the image. Unreachable today: the image
  never refuses (`hcSet::appendElement` grows). Goes with the decision above.
- **`FlareScribble`** (`flares.h:65-72`): no users - a scribble dot that is also a flare, another way to the same
  photosphere dot; its default and copy constructors print errors and leave the dot without a canvas.
  **For the gate: refactor or go.**
- **Flare as a value:** `scrib`/`scribImg` are handles into an image that owns the scribble (`engine/hcMenu.h:338`),
  so copies share them; `posInObject` is uninitialised until `addFlare` and `dump` prints it with `%u`; the
  default constructor prints "ERROR! Flare std constructor not implemented!" and is used only by `FlareScribble`'s.
  The colour chain is written twice (`:99-109`, `:389-399`).
- **FlareContainer's structure:** a `hcSetStorage<Flare>` *and* a `hcDCompoundFragment3D`; the set's API serves
  only the test, flares are never removed, so slots buy nothing and the bases' `clear()` collide (hence the casts,
  `:416-425`). `operator=` prints an error and does nothing. `const char *filename`.
- **The parser** (`:223-374`): char buffers, `strncpy`, `sprintf`, `atoi`, `line[0] == EOF`; the field buffers
  live outside the loop, so a short line inherits the previous record's fields. The report's fixed format is
  read correctly (tested); the rewrite keeps it field for field.
- **Audit:** S01/S07/S02 (pass A), M01 dismissed - `scrib` is a handle, the image owns the scribble - M02/M03
  (pass B), C01 `dump` (pass C), D01 (pass E). 58 warnings: 15 shadow, 12 sign-conversion, 7 old-style casts,
  5 unused parameters (the commented body's), 3 `-Wreorder` (FlareScribble), 3 `-Wformat`.

## Decided at the gate (2026-10-03)

- **FL1 and FL2 fixed**, each in its own commit with its test failing first.
- **The parked part: finished.** With F3 on, the flares in progress at the scene's date are drawn, each with a
  dot on the photosphere image, put there when it starts and taken off when it ends - as the EUV images follow
  the date. F3 alone no longer shows every flare; the call at `interpMagField.cpp:596`/`:618` becomes one.
- **Found after the gate, FL4** (pass B, the rewrite's test): the old parser made a flare of a line of blanks or
  a cut record, from the previous record's fields. Latent; fixed as its own commit (`bd3c753`), the rewrite being
  the fix, and reported to the user rather than asked: no input of the program reaches it.
- **FlareScribble refactored:** a dot made from a flare, in its class's colour, where the flare is on a given
  image. It becomes the dot the finished feature puts on the photosphere image.
- **Structure as planned:** the flares a `std::vector<Flare>` member, `size()`/`operator[]`; `init` folded into
  the constructor; `operator=` deleted; the filename a `const std::string &`; Flare a plain value - the event
  only: its arrow's slot and its dot are the container's, so a copy of a flare shares no handle.

## Plan

| # | Findings | Change | Behaviour | API / call sites | Pass |
| --- | --- | --- | --- | --- | --- |
| 1 | T | tests: the parser (every field, a record across midnight, no coordinates), the vectors (one per flare, at the flare's place, hidden), the compound's slot 20, a missing file, `addFlare` after | — | — | tests |
| 2 | FL1 | Carrington longitude L0 + W, in radians | **changed**: the flares move to where they were | — | fix `462d3fc` |
| 3 | FL2 | a missing report: no placeholder, slot 20 always | **changed**: no sphere | — | fix `5912e9c` |
| 3a | FL4 | the parser rewritten: a blank line skipped, a line that is no record reported | **changed**, latent | — | fix `bd3c753` |
| 4 | S01, S07, S02 | Flare a value (default member initialisers, rule of zero); FlareContainer constructed whole, `init` folded in, `operator=` deleted; the flares a `std::vector<Flare>` member instead of the `hcSetStorage<Flare>` base | preserved | the test's set access -> `size()`/`operator[]` | A |
| 5 | M02, M03 | the parser on `std::string`/`std::string_view`; `new` out of the bodies (`make_unique`, released into the object as its API takes it); `NULL` -> `nullptr` | preserved | `const std::string &` filename (the literal at `:283` converts) | B |
| 6 | C01 | `dump() const`, const references, `[[nodiscard]]`, one `colorOf(type)` | preserved | — | C |
| 7 | the parked part | finished: arrow and dot while the flare is in progress, with F3 | **changed**, as decided | `determineVisibility(date, shown, ...)`; `interpMagField.cpp:596`, `:613-619` | own commit, after B |
| 8 | L | PRINTERR, `<cstdio>`, includes | preserved | — | D |
| 9 | D01 | `\file`, the classes, every member | — | — | E |
| 10 | T | the contract | — | — | F |

## Deferred, with reason

- **The hand-made X5.0 flare** at `interpMagField.cpp:288-293`: InterplanetaryMagField's, its own unit.
- **A flare's arrow is scaled by its magnitude only** (`:407`; C5.0 and X5.0 alike, in width): the design, not
  a defect.

## Risks

- Scene 2 builds the container at start: an A/B of scene 2 at the level's end, as always.
- The GL fixture: the container makes GL objects; tests skip without a display (tests/support/headlessGL.h).
