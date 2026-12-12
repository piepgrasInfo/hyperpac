#!/bin/bash
# ab.sh <commit> <label> [scene] [rounds]: the tree at <commit> (git archive) against the checkout's working tree, each
# built in a copy under $PERF, measured alternately, each run after a two-minute cool-down - a hot CPU reads slow.
# Compare only the two arms of one run: absolute frame rates move with the machine's state.
# Check the machine first: a busy core's clock (/proc/cpuinfo), the load average, no stray hyperpac or test process.
. "$(dirname "$0")/env.sh"
commit=$1; label=$2; scene=$3; rounds=${4:-2}
build_shim || exit 1
rm -rf "$PERF/prev" && mkdir -p "$PERF/prev"
git -C "$REPO" archive "$commit" | tar -x -C "$PERF/prev"
prepare_tree "$PERF/prev"; set_scene "$PERF/prev" "$scene"
(cd "$PERF/prev" && make -j"$JOBS" all > build.log 2>&1) || { echo "prev build failed"; exit 1; }
mkdir -p "$PERF/work"
rsync -rlpc --exclude .git --exclude bin --exclude data --exclude .cache --exclude documentation/html "$REPO/" "$PERF/work/"
prepare_tree "$PERF/work"; set_scene "$PERF/work" "$scene"
(cd "$PERF/work" && make -j"$JOBS" all > build.log 2>&1) || { echo "work build failed"; exit 1; }
for r in $(seq 1 "$rounds"); do
    sleep 120; bash "$REPO/tools/perf/measure.sh" "$PERF/prev" "AB_${label}_before_${commit}_run$r" 60
    sleep 120; bash "$REPO/tools/perf/measure.sh" "$PERF/work" "AB_${label}_after_run$r" 60
done
