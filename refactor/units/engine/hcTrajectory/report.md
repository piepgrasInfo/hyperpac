# Refactored: engine/hcTrajectory

## engine/hcTrajectory — before → after

| | before | after |
| --- | ---: | ---: |
| audit score | 76 | 5 |
| high / medium / low | 3 / 13 / 35 | 0 / 0 / 5 |
| public members documented | 19 / 34 | 34 / 34 |
| compiler warnings (target files) | 71 | 0 |
| compiler warnings (other headers) | 0 | 0 |
| clang-tidy diagnostics | 524 | 64 |
| doxygen warnings | 28 | 2 |
| tests referencing the unit | 0 | 1 |

before: 2026-10-01T23:55:01 @ 03fb62c
after: 2026-10-02T01:43:47 @ 7baca2b (dirty tree: 3 files)

### Audit findings by id

| id | before | after |
| --- | ---: | ---: |
| C02 | 2 | 0 |
| C05 | 2 | 2 |
| D01 | 2 | 0 |
| D02 | 1 | 0 |
| D04 | 1 | 0 |
| L01 | 1 | 1 |
| L02 | 1 | 0 |
| L04 | 1 | 0 |
| L05 | 9 | 0 |
| L06 | 3 | 0 |
| L07 | 2 | 1 |
| L09 | 3 | 0 |
| L10 | 2 | 2 |
| L13 | 1 | 0 |
| M01 | 1 | 0 |
| M02 | 1 | 0 |
| M04 | 1 | 0 |
| M05 | 1 | 0 |
| M07 | 1 | 0 |
| M08 | 1 | 0 |
| S01 | 3 | 0 |
| S02 | 3 | 0 |
| S04 | 2 | 0 |
| S05 | 1 | 0 |
| S07 | 2 | 0 |
| S08 | 2 | 0 |
| S09 | 1 | 0 |
| T01 | 1 | 0 |

### Compiler warnings in the target files: 25 fixed, 0 new, 0 unchanged

**fixed**
- `engine/hcTrajectory.cpp:41` use of old-style cast to ‘class hcTrajectory*’ [-Wold-style-cast]
- `engine/hcTrajectory.cpp:188` declaration of ‘date’ shadows a member of ‘hcDTrajectory’ [-Wshadow]
- `engine/hcTrajectory.cpp:1295` use of old-style cast to ‘using uint = unsigned int’ {aka ‘unsigned int’} [-Wold-style-cast]
- `engine/hcTrajectory.cpp:276` declaration of ‘numDataPoints’ shadows a member of ‘hcTrajectory’ [-Wshadow]
- `engine/hcTrajectory.cpp:1240` conversion from ‘long int’ to ‘uint’ {aka ‘unsigned int’} may change value [-Wconversion]
- `engine/hcTrajectory.cpp:392` declaration of ‘year’ shadows a previous local [-Wshadow]
- `engine/hcTrajectory.cpp:372` variable ‘count’ set but not used [-Wunused-but-set-variable=]
- `engine/hcTrajectory.cpp:604` unused variable ‘month’ [-Wunused-variable]
- `engine/hcTrajectory.cpp:605` unused variable ‘dom’ [-Wunused-variable]
- `engine/hcTrajectory.cpp:609` unused variable ‘hour’ [-Wunused-variable]
- `engine/hcTrajectory.cpp:610` unused variable ‘minute’ [-Wunused-variable]
- `engine/hcTrajectory.cpp:611` unused variable ‘second’ [-Wunused-variable]
- `engine/hcTrajectory.cpp:634` variable ‘posHAED_c’ set but not used [-Wunused-but-set-variable=]
- `engine/hcTrajectory.cpp:642` variable ‘posHAE_s2’ set but not used [-Wunused-but-set-variable=]
- `engine/hcTrajectory.cpp:472` unused variable ‘j’ [-Wunused-variable]
- `engine/hcTrajectory.cpp:1157` declaration of ‘date’ shadows a member of ‘hcTrajectory’ [-Wshadow]
- `engine/hcTrajectory.cpp:624` declaration of ‘hrange’ shadows a member of ‘hcTrajectory’ [-Wshadow]
- `engine/hcTrajectory.cpp:645` declaration of ‘heclat’ shadows a member of ‘hcTrajectory’ [-Wshadow]
- `engine/hcTrajectory.cpp:646` declaration of ‘heclon’ shadows a member of ‘hcTrajectory’ [-Wshadow]
- `engine/hcTrajectory.cpp:1296` conversion to ‘uint’ {aka ‘unsigned int’} from ‘int’ may change the sign of the result [-Wsign-conversion]
- `engine/hcTrajectory.cpp:573` unused parameter ‘cadance’ [-Wunused-parameter]
- `engine/hcTrajectory.cpp:1192` use of old-style cast to ‘float’ [-Wold-style-cast]
- `engine/hcTrajectory.cpp:1188` use of old-style cast to ‘double’ [-Wold-style-cast]
- `engine/hcTrajectory.cpp:1361` variable ‘j’ set but not used [-Wunused-but-set-variable=]
- `engine/hcTrajectory.cpp:680` control reaches end of non-void function [-Wreturn-type]

### clang-tidy by check

| check | before | after |
| --- | ---: | ---: |
| misc-const-correctness | 183 | 33 |
| cppcoreguidelines-avoid-magic-numbers | 145 | 19 |
| cppcoreguidelines-owning-memory | 35 | 0 |
| bugprone-unused-local-non-trivial-variable | 32 | 0 |
| clang-analyzer-deadcode.DeadStores | 14 | 0 |
| cppcoreguidelines-pro-bounds-array-to-pointer-decay | 12 | 0 |
| bugprone-unchecked-string-to-number-conversion | 12 | 0 |
| modernize-use-nullptr | 12 | 0 |
| modernize-use-auto | 8 | 0 |
| cppcoreguidelines-explicit-virtual-functions,modernize-use-override | 7 | 0 |
| cppcoreguidelines-init-variables | 7 | 0 |
| clang-analyzer-optin.cplusplus.VirtualCall | 6 | 0 |
| cert-err33-c | 6 | 0 |
| modernize-return-braced-init-list | 2 | 4 |
| bugprone-integer-division | 2 | 2 |
| readability-delete-null-pointer | 4 | 0 |
| cppcoreguidelines-pro-type-member-init | 4 | 0 |
| clang-analyzer-security.ArrayBound | 4 | 0 |
| readability-simplify-boolean-expr | 2 | 2 |
| modernize-use-nodiscard | 2 | 2 |
| readability-static-accessed-through-instance | 3 | 0 |
| google-explicit-constructor | 3 | 0 |
| performance-unnecessary-value-param | 3 | 0 |
| cppcoreguidelines-narrowing-conversions | 3 | 0 |
| modernize-avoid-c-arrays | 2 | 0 |
| performance-enum-size | 1 | 1 |
| google-build-using-namespace | 1 | 1 |
| readability-container-size-empty | 2 | 0 |
| cppcoreguidelines-special-member-functions | 2 | 0 |
| modernize-use-using | 1 | 0 |
| readability-inconsistent-declaration-parameter-name | 1 | 0 |
| modernize-use-equals-default | 1 | 0 |
| misc-unused-parameters | 1 | 0 |
| clang-analyzer-core.NonNullParamChecker | 1 | 0 |

### doxygen by category

| category | before | after |
| --- | ---: | ---: |
| config | 2 | 2 |
| incomplete | 24 | 0 |
| stale-doc | 1 | 0 |
| undocumented | 1 | 0 |

## What changed, by pass

Two classes and the tools around them. **hcTrajectory** holds a spacecraft's positions over time, read from the
project's trajectory files; hcSpacecraft places Ulysses by it every frame. **hcDTrajectory** draws one as a line a
year each way around the date: the pink line of scene 2. The **tools** make the trajectory files: converters from
ACE's, SOHO's, Ulysses' and STEREO's formats, `createFromSpice`, `createSTEREOtrajectoryFromHEEQ` and
`reduceTrajectory`. They are parked, called only from commented-out lines in main.cpp. 132 + 1380 lines became
373 + 718, the header mostly documentation; the commented-out `convertTrajectoryFile` alone was ~240.

- **Gate** (`48976e4`):
  - TR1, TR7 and TR4/TR5 fixed;
  - the tools refactored, `convertStereo` finished;
  - TR14, the positions' precision, **deferred**, on two pages as asked (`positions-precision.pdf`).
- **Tests** (`93ae833`): 40 tests of the unit as it was, green plain and under ASan. Synthetic trajectories have
  values exact in float; the converters run on small inputs, the SPICE ones when the kernels are there. The
  window was characterized before judging it.
- **Follow-up** (`71c48c1`): the tests found three more:
  - TR15 and TR16 fixed;
  - TR6, the window's wrap after 136 years, **deferred** on one page as asked (`window-wrap.pdf`), its test
    pinning today's window.
- **Fixes**, each with its test failing first:
  - TR1 (`e3917fb`): the last date gave a heap-buffer-overflow; now it gives the last point;
  - TR7 (`a376966`): an empty trajectory's line called `exit(1)`; now it is empty, reported;
  - TR4/TR5 (`38bc56a`): a copy of an owner read freed memory, and assigning to a wrapper emptied the trajectory
    it wrapped, through the virtual `clear()`; copies and assignment now follow the ownership;
  - TR15 (`7be71b1`): the colatitude took float's pi, 6.5 km off at 1 AU;
  - TR16 (`19641ce`): a line that is not a date and three numbers became a point at the Sun; now it is
    reported and skipped;
  - `createFromSpice` (`8127310`): it wrote through a null `FILE*`;
  - `createSTEREOtrajectoryFromHEEQ` (`a461f5c`): each year file is read once, in year order. Before, a file
    without a year was read 13 times and the 2019 file not at all; the arrays leaked, and it returned true for
    nothing;
  - `convertStereo` (`e4d9790`): finished; it fell off a `bool` function (SIGILL).
- **A** (`3cbd764`):
  - default member initializers for `initNULL()`, explicit constructors, no friend;
  - hcDTrajectory `final`, with its own default constructor and its two-phase `init()`/`initDrawables()`
    private.
- **B** (`13bc250`):
  - one `std::vector` of points for four parallel owning arrays, the special members defaulted;
  - hcDTrajectory's noexcept moves follow the ownership;
  - `createFromSpice` takes a vector of kernels and writes through an ofstream;
  - SOHO's dates sorted in a vector, not `new`'d into an owning sorted list.
- **C** (`0c47e2d`): the getters, `evaluateAt*` and `save` const; `[[nodiscard]]` on the getters, `update()` and
  the tools; the locals const.
- **D** (`6c26c19`):
  - the commented-out code and the debug output gone, the converters' unused computations too;
  - `boost::format` out, `cerr` to `PRINTERR`, two messages mended, the TODO answered;
  - the enum without its typedef, the include guard named for the file;
  - hcDTrajectory's state private behind accessors;
  - `textureContainer.h`'s include that existed only for this file's TRUE/FALSE removed.
- **E** (`63d88da`): the file, the format, both classes, every member, enumerator and tool.
- **F** (`a058e94`):
  - `static_assert`s for the contract, and the moved-from lines;
  - a file the old code wrote, read whole.

  44 tests.
- **After the snapshot** (`7baca2b`): `Spicer::loadKernel` called as static, `empty()`, `secondsPerDay`, two
  intentional reads after a base's move marked.

## API changes and the call sites updated

Only the tests call the changed signatures; hcSpacecraft's calls compile unchanged.

**hcTrajectory:**
- the file constructor is `explicit`, with a separate default constructor;
- `init()`, `initNULL()`, `initArrays()` and `clear()` are gone; nothing outside called them;
- `save`, `evaluateAt`, `evaluateAtIndex` and `getDate` are const, and the getters `[[nodiscard]]`;
- `createFromSpice(const std::vector<std::string>&, const std::string&, …, const std::string&, uint)` replaces
  `(uint, std::string*, std::string, …, std::string, uint)`. It had no caller;
- `convertStereo` is static, like the other converters. It had no caller;
- `trajectoryFileID` is the enum itself, no longer a typedef of `trajectoryFileIdentifier`; the same name at the
  call sites.

**hcDTrajectory:**
- `final`, and its constructors from a file and from a trajectory are `explicit`. hcDSpacecraft
  direct-initialises both, which still compiles;
- `wrapped`, `ownsData`, `posFirst` and `posLast` are private, read through `trajectory()`, `ownsTrajectory()`,
  `firstShown()` and `lastShown()`. Only the tests used them;
- `init()`, `initDrawables()` and the `clear()` override are gone or private, with no caller outside.

**Free functions:**
- `reduceTrajectory` takes its names by reference;
- `createSTEREOtrajectoryFromHEEQ` is `[[nodiscard]]` and declared outside `#ifdef GUI`, as it is defined.

**Elsewhere:**
- `engine/textureContainer.h` no longer includes `hcImageFITS.h`, which it carried only for this file. The whole
  build and every test build without it.
- The Makefile's dependencies are regenerated.

## Behaviour changes (each one deliberate)

**From the fixes:**
- TR1, TR7, TR4/TR5: no crash, no exit, and no lost data where there were.
- TR15: every position moves by 4.4e-8 rad of colatitude, northwards; Ulysses' line by up to 35 km, invisible on
  screen.
- TR16: `data/trajectories/ace.uk`'s truncated last line is reported and skipped, not drawn at the Sun. No other
  data file loses a line; `ulysses.uk` keeps its 86 546.
- `createSTEREOtrajectoryFromHEEQ`:
  - reads every year present: `data/trajectories/stereob/` gives 2019 too, 595 583 lines;
  - leaves out files without a year;
  - returns false for nothing read.
- `convertStereo` now converts.

**From the passes:**
- `createFromSpice` and `convertUlysses` no longer print a line per date or per input line.
- The trajectory's two error messages go through `PRINTERR`, with file and line, and two messages read right.
- hcDTrajectory's default constructor reports an empty trajectory, where before it ended the program (TR7).

## Deliberately left, with reason

- **TR14 and TR6**: deferred by decision, explained on their pages, open in BUGS.md. `save` keeps six digits and
  the reader float; `update()` keeps its 32-bit casts, named in the code.
- **C05, `[[nodiscard]]` on `save`/`changeCadance`**: the converters ignore both results and return true. Making
  them heed the results would change what the converters return.
- **L07, an unscoped enum**: `enum class` would change call sites in hcSpacecraft (`TRAJ_UK` in its signatures);
  left to that unit. Of its eight values only `TRAJ_UK` is read, documented as such.
- **L10, six parameters of `createFromSpice`**: they are its request (kernels, target, span, file, step); a parked
  tool.
- **L01, `using namespace std`** in the source: the project allows it in a `.cpp`.
- **The virtual trajectory functions**: hcDTrajectory overrides them to answer for what it wraps. Through an
  `hcTrajectory&` a line still answers right.
- **clang-tidy, 64 left**:
  - 33 are the `PRINTMSG`/`PRINTERR` macros' non-const `mess`, which is hcTools' code;
  - 19 magic numbers are the converters' field numbers, unit factors and the line's colour, each documented where
    it stands;
  - 4 braced-init returns are style;
  - the interpolation's integer division to whole seconds is as before;
  - the window's De Morgan forms mirror the rule;
  - the rest are `save`/`changeCadance`'s nodiscard, the enum's size and the using-directive.

## Verification

- full build: `make -j16`, 0 errors. The pair has 0 warnings with the strict set (71 before), and doxygen reports 0
  (28 before).
- tests: `make check` — 60 of 60 binaries, 1176 tests; `test_hcTrajectory` 44, none skipped while the kernels are
  there.
- sanitizers: `make check-asan` — 60 of 60, 1180 tests, no report. TR1, TR4 and the STEREO leak were each shown
  under ASan before their fixes.
- `tools/genmakedeps.py --check`: up to date.
- real data: the STEREO rewrite read `data/trajectories/stereob/` whole, 595 583 lines. It agrees with `stb.uk`,
  the old function's output, on all 552 891 lines of 2006-2018: ranges within 6.8e-6, and 405 893 of the dates
  identical. TR16's rule rejects one line in all of `data/trajectories/*.uk`, `ace.uk`'s last.
- frame time: at level 8's end. evaluateAt is per-frame work for Ulysses: the same linear search as before.

## Commits

- plan, before-snapshot and `positions-precision.pdf` `48976e4` · tests `93ae833` · follow-up and
  `window-wrap.pdf` `71c48c1`
- fixes: TR1 `e3917fb` · TR7 `a376966` · TR4/TR5 `38bc56a` · TR15 `7be71b1` · TR16 `19641ce` · createFromSpice
  `8127310` · STEREO year files `a461f5c` · convertStereo `e4d9790`
- passes: A `3cbd764` · B `13bc250` · C `0c47e2d` · D `6c26c19` · E `63d88da` · F `a058e94` · after-snapshot
  `7baca2b`

## Addendum (2026-10-02): the deferred findings fixed

At hcSSObjects' gate the user had TR6 and TR14 fixed as their pages propose, each with its test failing first:
- TR6 `d85586b`: the window's distances are signed seconds. The wrap test expects [1499, 1499], and [0, 0] as far
  before the data.
- TR14 `8f94bfd`: 17 significant digits written, doubles read. A saved trajectory reads back bit for bit, and each
  converter's output as computed.

Not done: making `ulysses.uk` again from SPICE, which needs NAIF's Ulysses kernel. The pages' status sections say what
was done.
