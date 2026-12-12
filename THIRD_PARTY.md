# Third-party code, data and assets

Everything in or around hyperpac that its author did not make, with who provides it, on what terms, and how the
repository handles it: **bundled** (in git), **fetched** (`tools/fetch_external.sh` downloads it), **linked** (a system
library you install), or **open** (a decision is pending). Status of the research: 2026-10-13 (the licence, Pluto's
texture, hcCore and the daily trajectories: 2026-12-02; two images removed: 2026-12-03); the sources are the
providers' own pages, linked in each row. Where a provider's terms do not say whether copies may be redistributed in
a public repository, the item is fetched rather than bundled.

When you publish results made with the data, acknowledge the providers as the "Credit" column says.

## Code bundled in `extern/`

| item | provider | terms | status |
| --- | --- | --- | --- |
| `extern/hcCore/` (hcCore) | hyperpac's author - the base hyperpac shares with the author's other projects, a release of its own repository (<https://github.com/piepgrasInfo/hcCore>) | MIT (`extern/hcCore/LICENSE`; the copy here is v1.2.1) - compatible with the GPL | bundled |
| `extern/soil/` (SOIL and stb_image) | Jonathan Dummer; Sean Barrett | public domain (each file says so) | bundled |
| `extern/triangle/` (Triangle 1.6) | Jonathan Richard Shewchuk | free redistribution with its full header and no compensation; private, research and institutional use free; modified versions must stay freely available under his copyright; **distribution as part of a commercial system only by arrangement with the author** (`extern/triangle/triangle.c`, lines 17-35; <https://www.cs.cmu.edu/~quake/triangle.html>) | bundled, under its own terms - not under hyperpac's GPL, and not compatible with it (see the GPL note below) |

## Libraries linked, not bundled (install them; see README.md)

| library | used for | licence |
| --- | --- | --- |
| CSPICE (NASA/JPL NAIF) | ephemerides, reference frames | NAIF's rules for SPICE, <https://naif.jpl.nasa.gov/naif/rules.html>; **fetched** by `tools/fetch_external.sh cspice` into `extern/cspice/` |
| GLFW, GLEW, OpenGL | the window and GL | zlib/libpng (GLFW); modified BSD + MIT (GLEW) |
| FreeType | fonts | FreeType licence or GPL-2.0 |
| FreeImage | image files | FreeImage Public Licence or GPL-2.0/3.0 |
| CFITSIO | FITS files | NASA/HEASARC permissive licence |
| **FFTW 3** | the FITS images' Fourier filtering (`engine/hcImageFITS.cpp`) | **GPL-2.0-or-later** (<https://www.fftw.org/fftw3_doc/License-and-Copyright.html>) |
| **GSL** | random numbers, distributions (`engine/hcImage.cpp`) | **GPL-3.0** (<https://www.gnu.org/software/gsl/doc/html/gpl.html>) |
| Bullet | the physics wrapper | zlib |
| Assimp | 3D model import | BSD-3-Clause |
| Boost | lexical casts | Boost Software License 1.0 |
| GoogleTest | the tests | BSD-3-Clause |
| CUDA (optional, `CUDA=1`) | the GPU solvers | NVIDIA's CUDA EULA |

**GPL note.** hyperpac's own code is GPL-3.0-or-later (`LICENSE`), which FFTW (GPL-2.0-or-later) and GSL
(GPL-3.0-or-later) are compatible with. Triangle is not: its terms restrict commercial distribution, which the GPL
does not allow a combined work to do. So a binary that links hyperpac, the two GPL libraries *and* Triangle is not to
be distributed; the repository distributes source only, and building it for oneself is everyone's right. Open: an
additional permission to link Triangle, and a build without it - only `src/wrTriangle` uses it. (Not legal advice.)

## Fonts and images

| item | provider | terms | credit | status |
| --- | --- | --- | --- | --- |
| `data/Roboto-Regular.ttf` (version 1.00000, 2011) | Google, Christian Robertson | Apache-2.0 (the 2011 release's licence) | keep `data/Roboto-LICENSE.txt` beside it | bundled, with its licence |
| `textures/menu/checkbox_checked.png`, `checkbox_empty.png` | hyperpac's author | hyperpac's licence | - | bundled |
| planet textures (`data/starSystem0/textures/<body>.jpg`) | Solar System Scope (<https://www.solarsystemscope.com/textures/>) | CC BY 4.0: "use, adapt, and share these textures for any purpose, even commercially" | "Textures: Solar System Scope, CC BY 4.0" | fetched (`textures`). The author's former textures (origin unknown, two of them - `homer.gif`, `faces.png` - very likely others' copyrighted images) are not used |
| Pluto's texture (`data/starSystem0/textures/pluto.jpg`) | NASA: the global colour map of Pluto from New Horizons' Ralph/MVIC images (<https://science.nasa.gov/resource/pluto-global-color-map/>), in the page's 1280 x 640 rendition | NASA's images and media usage guidelines: NASA content "generally [is] not subject to copyright in the United States" and may be used for educational or informational purposes; NASA is to be acknowledged as the source, and no endorsement implied (<https://www.nasa.gov/nasa-brand-center/images-and-media/>) | "NASA/Johns Hopkins University Applied Physics Laboratory/Southwest Research Institute" | fetched (`textures`); the full 5926 x 2963 map is a progressive JPEG, which the image loader (SOIL) does not read |

`textures/` holds the author's own images only. Two others were removed on 2026-12-03 - a Swedish 1-m Solar Telescope
image (`spicules_sst_big.jpg`: its credit needs the observers, who could not be established) and the SOIL library's
test image (`img_test.png`). Parked code named them: `PFSS_visualization` reads the fetched `sun.jpg` now, and the
commented-out physics demo in `engine/application.cpp` still names both.

## Data

| item | provider | terms | credit | status |
| --- | --- | --- | --- | --- |
| `data/goes-xrs-report_2014.txt` | NOAA NCEI (formerly NGDC) | public domain in the US; NCEI applies CC0; citation encouraged (<https://www.ncei.noaa.gov/>, open data policy PD-10-2-02) | "NOAA NCEI" | bundled |
| `data/trajectories/d1/ace_d1.uk`, `soho_d1.uk` | hyperpac's author: daily positions of ACE and SOHO, written by hyperpac 0.2 (the files' headers say so) | the author's own data (the author's word, 2026-12-02), under hyperpac's licence | - | bundled |
| `config/crlist` | Carrington rotation start dates (public) | facts | - | bundled |
| SPICE generic kernels: `latest_leapseconds.tls`, `pck00010.tpc`, `de430.bsp` | NASA/JPL NAIF | "Redistribution of SPICE kernels distributed by NAIF is permitted as long as they have not been modified" (<https://naif.jpl.nasa.gov/naif/rules.html>); de430.bsp (114 MiB) exceeds GitHub's 100 MiB file limit | acknowledgement encouraged | fetched (`kernels`) |
| `heliospheric.tf` | William Thompson, NASA GSFC (SolarSoft sunspice) | US government work, no licence stated | - | fetched (`kernels`) |
| SOHO ephemerides `soho_1995.bsp` ... `soho_1998b.bsp` | unknown (made with MKSPK from `soho_1995.dat`, 2008) | unknown | - | not needed (no code loads them); not fetched |
| photospheric magnetograms (WSO, MDI, HMI, KPVT, GONG, ...) | see `documentation/data.md` | see there | see there | fetched (`magnetogram <obs> <CR>`); none bundled |
| PFSS solutions (`data/PFSS/output/`) | computed by hyperpac from a magnetogram | - | the magnetogram's provider | made locally (scene 2, key X) |
