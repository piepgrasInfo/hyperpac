# tools/perf - hyperpac without a display

The refactoring checked every level's end by rendering the program's scenes headless and comparing the frames pixel
by pixel, and by timing them in A/B runs between commits. These are those tools.

- **`headless.c`** - an `LD_PRELOAD` shim that runs the unmodified program on GLFW's null platform with an EGL context
  (Mesa's software rasteriser, llvmpipe), as the tests' `tests/support/headlessGL.h` does. With `HYPERPAC_SHOTS="5 20"`
  it reads the framebuffer back at those seconds into `HYPERPAC_SHOT_DIR` as PPM files; `HYPERPAC_KEYS="3:73"` presses
  GLFW key 73 (I) at 3 s; `HYPERPAC_QUIT_AFTER=N` presses Escape at N s, so the program ends through main();
  `HYPERPAC_FPS=1` prints the frames of each second, `shim: 158 fps` (the program itself shows its frame rate only in
  the window, since 0.7 - older commits print theirs as well, which `measure.sh` does not read). Built by the
  scripts on first use (`gcc ... -ldl -lglfw`).
- **`shots.sh <scene> <outdir> [seconds] [tree]`** - a copy of the working tree built showing a scene, one frame read
  back. `compare_ppm.py a.ppm b.ppm` says whether two frames are identical, or how much they differ.
- **`ab.sh <commit> <label> [scene] [rounds]`** - the tree at a commit against the working tree, built side by side,
  measured alternately (`measure.sh`: 60 s after 10 s of warm-up, each run after a two-minute cool-down). Compare only
  the two arms of one run; check the machine first (a busy core's clock, the load, no stray process).

Builds and results go to `$HYPERPAC_PERF_DIR` (default `~/.cache/hyperpac/perf`); the data to `$HYPERPAC_DATA`
(default the checkout's `data/`). `env.sh` holds the settings. Absolute paths for output directories.
