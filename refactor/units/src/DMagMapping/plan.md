# Refactoring plan: src/DMagMapping

Files: `src/DMagMapping.h`, `src/DMagMapping.cpp`. Classes: DMagMapping.
Snapshot `before` taken 2026-10-11T14:49:44 @ 162ba6b.

| | before |
| --- | ---: |
| audit score (high / medium / low) | 31 (1 / 5 / 16) |
| public members documented | 1 / 11 |
| compiler warnings in the target files | 20 |
| clang-tidy diagnostics | 13 |
| doxygen warnings | 17 |
| tests referencing the unit | none |

Call sites (`usages.py`): 11 files outside the unit. Live: DPFSSsolution (owns the inverse and forward maps: new,
createAtHeight with floats, importBinary, create3Dobject, setVisibility; the Sun lends their fragments), euv (a
mapping per EUV map: importBinary or createAtHeight, create3Dobject, setVisibility), interpMagField (casts the inverse
map's fragments to Magline3D), visMagfield (reads the lattice); test_DPFSSsolution pins the float height.

## Findings that decide the plan

Read in full; a scratch probe (deleted) mapped a radial PFSS solution at the grid's top (5 x 10) in a headless GL
context.

- **DMM1, createAtHeight** (`DMagMapping.h:27`; BUGS.md, from DPFSSsolution): takes the height and the latitude bound
  as `float`, so it hides MagMapping's virtual createAtHeight instead of overriding it. Called through a MagMapping&,
  the lines are traced but not drawn (probe: 0 fragments). The floats move the map: 48 m below the grid's top
  (1738749952 for 1738750000), maxSinLat 0.899999976 for 0.9; the callers cast to float for it.
- **DMM2, create3Dobject's visibility** (`DMagMapping.cpp:101-103`): it saves `visible` after hcDObject3D::init() has
  reset it to true - so a mapping is always visible after create3Dobject (probe: a fresh one, invisible, is visible
  after createAtHeight). Scene 2 relies on it (the maps' lines are drawn with key I). **Kept**: the dance removed,
  the behaviour said.
- **DMM3, copies** (`DMagMapping.cpp:9-38`): a copy's fragments are hcDObject3D's copies - plain hcDFragmentND, not
  Magline3D (probe: typeid) - where interpMagField casts the inverse map's fragments to Magline3D (undefined on a
  copy); nothing copies a DMagMapping (euv's holder is not copyable, DPFSSsolution holds pointers). The copy
  constructor default-constructs hcDObject3D, then assigns twice (init, then the bases' assignments).
- **Structure:** initNULL/clear only set `visible` false; init(4097) and create3Dobject's init(4095) differ for no
  reason (the set grows); a C cast to reach the base's `lastOccSlot` member; the commented elliptical conversion is
  MagMapping::createAtHeight's live code; `//bool visible` is the base's member. No docs, no tests.
- **For euv's unit:** euv calls create3Dobject after createAtHeight, which made it already - the mapping drawn twice
  over (harmless).

## Plan

| # | Findings | Change | Behaviour | API / call sites | Pass |
| --- | --- | --- | --- | --- | --- |
| 1 | T01 | characterization: a mapping created is drawn, a Magline3D a line, coloured by kind; visible after; setVisibility reaches every fragment; a mapping read from a file drawn by create3Dobject; copies and assignment | - | - | tests |
| 2 | DMM1 | createAtHeight(hcFloat) `override` | changed: the exact height and bound; through MagMapping& it draws | DPFSSsolution 2, euv 1 (the casts dropped); test_DPFSSsolution's pin | fix |
| 3 | DMM3 | per the question | changed | - | fix |
| 4 | S01, S07 | initNULL/clear gone; the constructors set `visible` false; init one slot count | preserved | initNULL, clear removed (no caller outside) | A |
| 5 | DMM2 | create3Dobject: visible, said so | preserved | - | A |
| 6 | M02 | the new Magline3D handed to appendFragment as the set's documented ownership (a unique_ptr released into it) | preserved | - | B |
| 7 | - | const, the C cast, the parked comments per the question | preserved | - | C, D |
| 8 | D01 | \file, the class, every member | - | - | E |
| 9 | - | strict warnings (20), the contract | - | - | F |

## Behaviour changes proposed

- DMM1 and DMM3, as the questions decide.

## Deferred, with reason

- euv's second create3Dobject: euv's call site, not a signature change - a BUGS row for euv.

## Questions for the user (answered at the gate, 2026-10-11)

- DMM1: **override with hcFloat** - the callers' casts dropped, the pin updated.
- DMM3: **delete the copies**.
- The parked comments: **refactor**.

The questions as asked:

- DMM1: override with hcFloat (the callers' casts and the test pin follow)?
- DMM3: copies - delete them, rebuild the Magline3D fragments in a copy, or leave?
- The parked comments (the elliptical conversion now in MagMapping, `//bool visible`): refactor or go?

## Risks

- Scene 2 draws these maps (key I): the smoke shot with key I is the check that DMM1/DMM2 change nothing on screen.
