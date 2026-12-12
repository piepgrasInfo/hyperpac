#!/bin/bash
# shots.sh <scene> <outdir> [seconds] [tree]: a tree (default: a copy of the checkout's working tree) built showing
# <scene>, one frame read back <seconds> (default 5) after the main loop started, as <outdir>/shot_00_<s>s.ppm.
# HYPERPAC_KEYS="3:73" presses I (GLFW key 73) at 3 s - scene 2 then loads a PFSS solution. Absolute paths only.
. "$(dirname "$0")/env.sh"
scene=$1; out=$2; secs=${3:-5}; tree=${4:-$PERF/work}
build_shim || exit 1
mkdir -p "$out"
if [ "$tree" = "$PERF/work" ]; then
    mkdir -p "$tree"
    rsync -rlpc --exclude .git --exclude bin --exclude data --exclude .cache --exclude documentation/html "$REPO/" "$tree/"
    prepare_tree "$tree"
fi
set_scene "$tree" "$scene"
(cd "$tree" && make -j"$JOBS" all > build.log 2>&1) || { echo "build failed"; exit 1; }
cd "$tree/bin"
LIBGL_ALWAYS_SOFTWARE=1 HYPERPAC_SHOTS="$secs" HYPERPAC_SHOT_DIR=$out LD_PRELOAD=$SHIM ./hyperpac > "$out/run.log" 2>&1 &
hp=$!
t0=$(date +%s)
until grep -q "main loop: running" "$out/run.log" 2>/dev/null || [ $(( $(date +%s) - t0 )) -gt 400 ] || ! kill -0 $hp 2>/dev/null; do sleep 2; done
for i in $(seq 1 90); do ls "$out"/*.ppm >/dev/null 2>&1 && break; sleep 1; done
sleep 1; kill -INT $hp 2>/dev/null; sleep 2; kill -9 $hp 2>/dev/null; wait $hp 2>/dev/null
ls "$out"/*.ppm 2>/dev/null | head -1
