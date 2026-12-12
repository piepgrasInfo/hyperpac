#!/bin/bash
# measure.sh <tree> <label> [seconds]: runs <tree>/bin/hyperpac without a display; the frame rate over <seconds> of the
# main loop after 10 s of warm-up (the shim prints the frames once a second, HYPERPAC_FPS): median, mean, min, max
. "$(dirname "$0")/env.sh"
tree=$1; label=$2; secs=${3:-60}
build_shim || exit 1
log=$PERF/logs/run_${label}.log
cd "$tree/bin" || exit 1
HYPERPAC_FPS=1 LIBGL_ALWAYS_SOFTWARE=1 LD_PRELOAD=$SHIM ./hyperpac > "$log" 2>&1 &
pid=$!
until grep -q "main loop: running" "$log" 2>/dev/null; do sleep 1; kill -0 $pid 2>/dev/null || { echo "$label: ended early"; exit 1; }; done
sleep $((10 + secs)); kill -INT $pid 2>/dev/null; sleep 1; kill -9 $pid 2>/dev/null; wait $pid 2>/dev/null
# the median as well as the mean: a few seconds of someone else's load pull the mean, not the median
awk -v label="$label" -v secs=$secs '/main loop: running/{go=1; next} go && /^shim: [0-9]+ fps$/{n++; if(n>10 && n<=10+secs){v=$(NF-1); s+=v; k++; a[k]=v; if(min==""||v<min)min=v; if(v>max)max=v}}
     END{asort(a); printf "%-34s median %4d fps, mean %7.2f fps  %6.1f ms/frame  (min %d, max %d, %d s)\n", label, a[int(k/2)+1], s/k, 1000*k/s, min, max, k}' "$log" | tee -a "$PERF/logs/results.txt"
