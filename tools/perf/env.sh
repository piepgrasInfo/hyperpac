# sourced by the perf scripts: where the checkout is, where builds and results go, where the shim is
REPO=${HYPERPAC_REPO:-$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)}
PERF=${HYPERPAC_PERF_DIR:-${XDG_CACHE_HOME:-$HOME/.cache}/hyperpac/perf}
DATA=${HYPERPAC_DATA:-$REPO/data}				# the full data folder (git tracks only part of it)
SHIM=$PERF/headless.so
JOBS=${JOBS:-$(nproc)}
mkdir -p "$PERF/logs"

# the shim built once, from tools/perf/headless.c
build_shim()
{
	[ "$SHIM" -nt "$REPO/tools/perf/headless.c" ] && return 0
	gcc -shared -fPIC -O2 -o "$SHIM" "$REPO/tools/perf/headless.c" -ldl -lglfw || { echo "shim: build failed"; return 1; }
}

# a copy of a tree with the data and CSPICE it needs: data/ linked, cspice.a copied from the checkout
prepare_tree()
{
	local tree=$1
	rm -rf "$tree/data"; ln -s "$DATA" "$tree/data"
	mkdir -p "$tree/bin" "$tree/extern"
	[ -e "$REPO/extern/cspice.a" ] && cp "$REPO/extern/cspice.a" "$tree/extern/"
	[ -d "$REPO/extern/cspice" ] && cp -r "$REPO/extern/cspice" "$tree/extern/"
	return 0
}

# the scene a build shows first: engine/drawfunc.cpp's firstAppShown, set in the copy only
set_scene()
{
	local tree=$1 scene=$2
	[ -z "$scene" ] && return 0
	sed -i "s/^constexpr std::size_t firstAppShown = [0-9]*;/constexpr std::size_t firstAppShown = $scene;/" "$tree/engine/drawfunc.cpp"
	touch "$tree/engine/drawfunc.cpp"
}
