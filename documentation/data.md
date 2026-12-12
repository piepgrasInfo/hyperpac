# Data

hyperpac runs from `bin/` and reads its data from `../data/` (`dirData`, `src/filenames.h`) and its configuration from
`../config/`. Git tracks only a small part of `data/`; the rest is downloaded (`tools/fetch_external.sh`) or computed
by the program. Terms and credits for every item: `THIRD_PARTY.md`.

| folder | what | where it comes from |
| --- | --- | --- |
| `data/Roboto-Regular.ttf` | the menus' and overlays' font | in git |
| `data/goes-xrs-report_2014.txt` | NOAA's GOES X-ray flare list for 2014, scene 2's flares | in git |
| `data/trajectories/d1/` | daily ACE and SOHO positions, the author's own data (written by hyperpac 0.2) | in git |
| `data/trajectories/*.uk` | spacecraft trajectories of scene 2 (ACE, SOHO, STEREO, Ulysses, Voyager, PSP) | **not provided**: without `ulysses.uk` the star system shows no Ulysses and says so once, at its start |
| `data/kernels/` | SPICE kernels: leap seconds, planetary constants, DE430, heliospheric frames | `tools/fetch_external.sh kernels` |
| `data/starSystem0/textures/` | the bodies' textures, `<body>.jpg` (baseline JPEG: the loader reads no progressive ones) | `tools/fetch_external.sh textures` |
| `data/PFSS/input/` | photospheric synoptic magnetograms, one per Carrington rotation | `tools/fetch_external.sh magnetogram <obs> <CR>` |
| `data/PFSS/output/<CR>/`, `data/PFSS/superconfig.cfg` | computed PFSS solutions, their magnetic mappings, and the list of them (137 MB a rotation) | computed: scene 2, key **X**, or `hyperpac --compute` |

## The PFSS demo

```sh
./setup.sh                          # the packages, the downloads below, the build; offers the computation
cd bin && ./hyperpac                # scene 2, the star system, shows first
```

`setup.sh` fetches with `tools/fetch_external.sh demo`: CSPICE, the kernels, the textures and SOHO/MDI's map of
Carrington rotation 2066. By hand: that line, then `make -j"$(nproc)"`.

**A build without CUDA warns that this takes a very long time** - possibly several hours a map, step 1 on the CPU -
when it is built, when it starts and in the scene's notice.

Without a solution scene 2 shows the solar system from above and says what to do: **X** computes the PFSS solution
of every map in `data/PFSS/input/` on a thread of its own, while the program goes on. Five steps a map, each with
its progress bar, its share and the time left:

| step | what | on this laptop (GeForce MX550, 12 CPU threads) |
| --- | --- | --- |
| 1 | Laplace's equation solved on the 35 x 87 x 175 grid: on the GPU in a build with CUDA, else on the CPU | 7.5 minutes on the GPU; possibly several hours on the CPU (1.3 sweeps a second against the GPU's 40 in its first 370 of 17 500 - not run to the end; the build is `-O0`) |
| 2 | 20 000 field lines traced from the source surface, for the maps of the overlay | 6 minutes |
| 3 | 20 000 traced from the photosphere | 1 minute |
| 4, 5 | the 450 lines drawn from each | seconds |

The solver's bar is an estimate from how its convergence goes; the tracing's bars count lines. Each step's result is
saved when it is done and not computed again: quitting stops the computation within a solver sweep or a field line,
and the next **X** goes on with the first step that is missing. When all is done the solutions are loaded - listed
in `data/PFSS/superconfig.cfg` - and the scene shows the Sun close up with its field lines, as it does at every
later start: the photosphere's map on the Sun, the field's maps in the overlay (**F2**). **I** loads the listed
solutions by hand, **Home** returns to the start view.

`bin/hyperpac --compute` (from `bin/`) does the same without a window, a progress line every ten seconds; Ctrl+C
stops it as quitting does.

## Supported photospheric magnetograms

The loader (`SynPhotMagfield::load`, `src/synPhotMagfield.cpp`) recognises a map's observatory by its file name
(`getOriginIDfromPhotFilename`, `src/filenames.cpp`; the identifiers are `originID`, `src/enum.h`). All are synoptic
maps - the whole Sun over one Carrington rotation, in sine-latitude - in line-of-sight field.

| `originID` | name | observatory | file name (case-insensitive) | rotations | download (`magnetogram <obs> <CR>`) | credit the provider asks for |
| --- | --- | --- | --- | --- | --- | --- |
| `ORIGIN_WSO` | WSO | Wilcox Solar Observatory, Stanford | `WSO.<CR>.F.txt` | 1614-today | `wso`: `http://wso.stanford.edu/synoptic/WSO.<CR>.F.txt` | acknowledge WSO as the source, notify WSO, send papers; cite Duvall et al. 1977 (<http://wso.stanford.edu/DataPolicy.html>) |
| `ORIGIN_NSOGONG` | GONG | NSF NSO, Global Oscillation Network Group (NISP) | `mrmqs<yymmdd>t<hhmm>c<CR>_000.fits` (integral rotation map, no zero-point correction) | GONG's era | `gong`: found in `https://gong2.nso.edu/oQR/mqs/<yyyymm>/mrmqs<yymmdd>/`, gunzipped | "This work utilizes data from the U.S. National Science Foundation (NSF) Global Oscillation Network Group (GONG), built and operated by the NSF National Solar Observatory (NSO) Integrated Synoptic Program (NISP)." (<https://nso.edu/data/>) |
| `ORIGIN_NSOKPVT` | KPVT | NSO, Kitt Peak Vacuum Telescope | `m<CR>f.fits` | 1625-2007 | `kpvt`: `https://nispdata.nso.edu/ftp/kpvt/synoptic/mag/m<CR>f.fits` | customary: "NSO/Kitt Peak data used here are produced cooperatively by NSF/NOAO, NASA/GSFC and NOAA/SEL." (from papers; no official page found) |
| `ORIGIN_SOHOMDI` | MDI | SOHO/MDI (ESA/NASA), Stanford | `synop_Ml_0.<CR>.fits` | SOHO's MDI era (1996-2010) | `mdi`: `http://soi.stanford.edu/magnetic/synoptic/carrot/M/<CR>/synop_Ml_0.<CR>.fits` | "Courtesy of SOHO/MDI consortium. SOHO is a project of international cooperation between ESA and NASA." (<https://soho.nascom.nasa.gov/data/summary/copyright.html>) |
| `ORIGIN_SOHOMDI_DAILY` | MDIDAILY | SOHO/MDI daily-updated synoptic maps | `mdisynop.<NNNNNN>.fits` | 1996-2011 (files 001216-006580) | not fetched: the archive's files (`http://soi.stanford.edu/magnetic/synoptic/mdi/fits/`) lack the `CDELT2` key the loader requires | as MDI |
| `ORIGIN_VER_DAILY` | VERDAILY | "daily Verbeek maps" (the loader's own words) - a collaborator's product | `verdaily<yyyymmdd>.fits` | - | not fetched: no public archive found | - |
| `ORIGIN_SDOHMI` | HMI | SDO/HMI (NASA), Stanford JSOC | `hmi.Synoptic_Ml.<CR>.fits` | SDO's era (2010-today) | `hmi`: `https://jsoc1.stanford.edu/data/hmi/synoptic/hmi.Synoptic_Ml.<CR>.fits` | "Courtesy of NASA/SDO and the AIA, EVE, and HMI science teams." (<https://sdo.gsfc.nasa.gov/data/rules.php>) |
| `ORIGIN_OWN` | OWN | hyperpac's own format | `<CR>_<...>_<...>.fits` | - | made by the program | - |

The terms in short (`THIRD_PARTY.md` has the sources): none of the observatories' pages grants redistribution of
copies in a public repository explicitly - SOHO's and SDO's allow non-commercial use without authorisation; NSO's
website terms forbid redistributing its contents without permission; WSO's policy asks to be notified - so maps are
downloaded from the providers, never bundled. No download needs an account.
