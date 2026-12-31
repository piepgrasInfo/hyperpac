#!/bin/bash
# setup.sh - from a fresh clone to a program that runs: the system's packages checked (and installed, if you agree),
# what hyperpac needs but does not redistribute fetched, the program built, and the demo's PFSS solution offered.
#
#   ./setup.sh                  asks before it installs packages and before it computes
#   ./setup.sh --yes            installs the missing packages without asking (sudo still asks for your password)
#   ./setup.sh --no-install     names missing packages, installs nothing
#   ./setup.sh --compute        computes the demo's PFSS solution without asking; --no-compute never does
#   ./setup.sh --check          runs the tests after the build (make check; needs GoogleTest)
#   ./setup.sh CUDA=0           passes variables on to make: CUDA=0 or CUDA=1, CUDAPATH=...
#   ./setup.sh -j 4             the build's parallel jobs (default: the number of processors)
#
# Each step keeps what is there: run it again after a failed download, or after pulling a new version.
# The steps alone: tools/fetch_external.sh (the downloads), make (the build), bin/hyperpac --compute (the solution).
set -euo pipefail
ROOT=$(cd "$(dirname "$0")" && pwd)
cd "$ROOT"

assume_yes=0; install=ask; compute=ask; check=0; jobs=$(nproc 2>/dev/null || echo 2); make_vars=()
while [ $# -gt 0 ]; do
	case $1 in
	-y|--yes)       assume_yes=1 ;;
	--no-install)   install=no ;;
	--compute)      compute=yes ;;
	--no-compute)   compute=no ;;
	--check)        check=1 ;;
	-j)             jobs=${2:?-j needs a number}; shift ;;
	-j*)            jobs=${1#-j} ;;
	CUDA=*|CUDAPATH=*) make_vars+=("$1") ;;
	-h|--help)      sed -n '2,15p' "$0" | sed 's/^# \{0,1\}//'; exit 0 ;;
	*)              echo "setup.sh: unknown argument '$1' (--help lists them)" >&2; exit 2 ;;
	esac
	shift
done

if [ -t 1 ]; then bold=$'\e[1m'; red=$'\e[31m'; green=$'\e[32m'; yellow=$'\e[33m'; off=$'\e[0m'
else bold=; red=; green=; yellow=; off=; fi
step()  { echo; echo "${bold}== $*${off}"; }
ok()    { echo "   ${green}ok${off}  $*"; }
warn()  { echo "   ${yellow}!${off}   $*"; }
fail()  { echo; echo "${red}setup.sh: $*${off}" >&2; exit 1; }
ask()   # ask <question> <default y|n>: true for yes; without a terminal to ask on, the answer is no
{
	local answer default=$2 prompt="[y/N]"
	[ "$default" = y ] && prompt="[Y/n]"
	if [ ! -t 0 ]; then echo "   $1 $prompt - no terminal to ask on: no"; return 1; fi
	read -r -p "   $1 $prompt " answer || answer=
	answer=${answer:-$default}
	[[ $answer =~ ^[YyJj] ]]
}

echo "${bold}hyperpac setup${off} - $(awk '/^VERSION_MAJOR/{a=$3} /^VERSION_MINOR/{b=$3} /^VERSION_PATCH/{c=$3} END{print "version " a "." b "." c}' Makefile)"
[ "$(uname -s)" = Linux ] || fail "hyperpac builds on Linux only (this is $(uname -s))"

#-----------------------------------------------------------------------------------------------------------------------
# 1. the system's packages
#-----------------------------------------------------------------------------------------------------------------------
step "1/4 the compiler, the tools and the libraries"

if   command -v apt-get >/dev/null; then pm=apt
elif command -v pacman  >/dev/null; then pm=pacman
elif command -v dnf     >/dev/null; then pm=dnf
else pm=; fi

# what is needed: a name, how it is probed, and its package on Debian/Ubuntu | Arch | Fedora
#   cmd:<program>   a program on the PATH
#   lib:<header>[+<header>]:<link flags>   headers that compile, in that order, and a library that links, with the
#                                          Makefile's include paths
needs=(
	"C++ compiler|cmd:g++|g++|gcc|gcc-c++"
	"make|cmd:make|make|make|make"
	"curl|cmd:curl|curl|curl|curl"
	"tar|cmd:tar|tar|tar|tar"
	"gzip|cmd:gzip|gzip|gzip|gzip"
	"OpenGL and GLU|lib:GL/glu.h:-lGLU -lGL|libglu1-mesa-dev|glu|mesa-libGLU-devel"
	"GLEW|lib:GL/glew.h:-lGLEW|libglew-dev|glew|glew-devel"
	"GLFW|lib:GLFW/glfw3.h:-lglfw|libglfw3-dev|glfw|glfw-devel"
	"X11|lib:X11/Xlib.h:-lX11|libx11-dev|libx11|libX11-devel"
	"Xxf86vm|lib:X11/Xlib.h+X11/extensions/xf86vmode.h:-lXxf86vm|libxxf86vm-dev|libxxf86vm|libXxf86vm-devel"
	"Xrandr|lib:X11/Xlib.h+X11/extensions/Xrandr.h:-lXrandr|libxrandr-dev|libxrandr|libXrandr-devel"
	"Xi|lib:X11/Xlib.h+X11/extensions/XInput2.h:-lXi|libxi-dev|libxi|libXi-devel"
	"Xinerama|lib:X11/Xlib.h+X11/extensions/Xinerama.h:-lXinerama|libxinerama-dev|libxinerama|libXinerama-devel"
	"Xcursor|lib:X11/Xcursor/Xcursor.h:-lXcursor|libxcursor-dev|libxcursor|libXcursor-devel"
	"FreeType|lib:ft2build.h:-lfreetype|libfreetype-dev|freetype2|freetype-devel"
	"FreeImage|lib:FreeImage.h:-lfreeimage|libfreeimage-dev|freeimage|freeimage-devel"
	"CFITSIO|lib:fitsio.h:-lcfitsio|libcfitsio-dev|cfitsio|cfitsio-devel"
	"FFTW|lib:fftw3.h:-lfftw3|libfftw3-dev|fftw|fftw-devel"
	"GSL|lib:gsl/gsl_math.h:-lgsl -lgslcblas|libgsl-dev|gsl|gsl-devel"
	"Bullet|lib:btBulletDynamicsCommon.h:-lBulletDynamics -lBulletCollision -lLinearMath|libbullet-dev|bullet|bullet-devel"
	"Assimp|lib:assimp/scene.h:-lassimp|libassimp-dev|assimp|assimp-devel"
	"Boost (headers)|lib:boost/lexical_cast.hpp:|libboost-dev|boost|boost-devel"
)
[ $check = 1 ] && needs+=("GoogleTest|lib:gtest/gtest.h:-lgtest -lpthread|libgtest-dev|gtest|gtest-devel")

probe_dir=$(mktemp -d); trap 'rm -rf "$probe_dir"' EXIT
probe()     # probe <cmd:...|lib:...>: true when it is there
{
	local what=$1
	case $what in
	cmd:*) command -v "${what#cmd:}" >/dev/null ;;
	lib:*) command -v g++ >/dev/null || return 1
	       local rest=${what#lib:} header=${what#lib:}; header=${header%%:*}; local flags=${rest#*:}
	       { printf '#include <%s>\n' ${header//+/ }; echo 'int main(){return 0;}'; } > "$probe_dir/p.cpp"
	       # shellcheck disable=SC2086 # the link flags are words
	       g++ -std=c++23 -I/usr/include/bullet -I/usr/include/freetype2 "$probe_dir/p.cpp" -o "$probe_dir/p" $flags \
	           >/dev/null 2>&1 ;;
	esac
}

check_packages()    # fills missing_names and missing_pkgs
{
	missing_names=(); missing_pkgs=()
	local entry name what apt arch fedora
	for entry in "${needs[@]}"; do
		IFS='|' read -r name what apt arch fedora <<< "$entry"
		if probe "$what"; then continue; fi
		missing_names+=("$name")
		case $pm in apt) missing_pkgs+=("$apt") ;; pacman) missing_pkgs+=("$arch") ;; dnf) missing_pkgs+=("$fedora") ;; esac
	done
	# the compiler has to know C++23 (GCC 13 or newer is what the project is built with), and what hcCore uses of it
	if command -v g++ >/dev/null; then
		printf '#include <bit>\n#include <ranges>\n#include <string>\nint main(){ return std::ranges::size(std::views::iota(0,1)) == 1 && std::byteswap(1u) == 0x01000000u && std::string("ab").contains("b") ? 0 : 1; }\n' \
			> "$probe_dir/c.cpp"
		if ! g++ -std=c++23 "$probe_dir/c.cpp" -o "$probe_dir/c" >/dev/null 2>&1; then
			fail "$(g++ -dumpfullversion) does not compile C++23 - hyperpac needs GCC 13 or newer"
		fi
	fi
}

joined() { local IFS=,; echo "$*" | sed 's/,/, /g'; }

install_command()
{
	case $pm in
	apt)    echo "sudo apt-get install -y ${missing_pkgs[*]}" ;;
	pacman) echo "sudo pacman -S --needed ${missing_pkgs[*]}" ;;
	dnf)    echo "sudo dnf install -y ${missing_pkgs[*]}" ;;
	esac
}

for v in "${make_vars[@]+"${make_vars[@]}"}"; do
	if [ "$v" = CUDA=1 ] && ! command -v nvcc >/dev/null; then
		fail "CUDA=1, but nvcc is not on the PATH: install the CUDA toolkit, or build without it (CUDA=0)"
	fi
done

check_packages
if [ ${#missing_names[@]} -eq 0 ]; then
	ok "g++ $(g++ -dumpfullversion), make, curl and all libraries are there"
else
	warn "missing: $(joined "${missing_names[@]}")"
	[ -n "$pm" ] || fail "no apt, pacman or dnf here: install these with your system's package manager, then run setup.sh again"
	cmd=$(install_command)
	echo "   to install them:  $cmd"
	if [ $install = no ]; then
		fail "not installed (--no-install): run the line above, then setup.sh again"
	fi
	if [ $assume_yes = 1 ] || ask "install them now?" y; then
		[ $pm = apt ] && sudo apt-get update -qq
		$cmd
		check_packages
		[ ${#missing_names[@]} -eq 0 ] || fail "still missing after the installation: $(joined "${missing_names[@]}")"
		ok "installed"
	else
		fail "not installed: run the line above, then setup.sh again"
	fi
fi

#-----------------------------------------------------------------------------------------------------------------------
# 2. what hyperpac needs but does not redistribute
#-----------------------------------------------------------------------------------------------------------------------
step "2/4 the downloads: CSPICE, SPICE kernels, planet textures, SOHO/MDI's magnetogram of rotation 2066"
echo "   about 250 MB the first time (the DE430 ephemeris alone is 114 MB); what is there already is kept"
tools/fetch_external.sh demo || fail "a download failed - run setup.sh again to continue it"
ok "everything fetched (terms and credits: THIRD_PARTY.md)"

#-----------------------------------------------------------------------------------------------------------------------
# 3. the build
#-----------------------------------------------------------------------------------------------------------------------
step "3/4 the build"
# CUDA: the Makefile builds the GPU solver when nvcc is on the PATH; where CUDA is not in /opt/cuda, it is told where
has_var() { local v; for v in "${make_vars[@]+"${make_vars[@]}"}"; do [[ $v == "$1"=* ]] && return 0; done; return 1; }
if ! has_var CUDAPATH && command -v nvcc >/dev/null && [ ! -d /opt/cuda ]; then
	make_vars+=("CUDAPATH=$(dirname "$(dirname "$(readlink -f "$(command -v nvcc)")")")")
fi
echo "   make -j$jobs ${make_vars[*]+"${make_vars[*]}"}   (a few minutes; the log goes to bin/setup-build.log)"
mkdir -p bin
if ! make -j"$jobs" "${make_vars[@]+"${make_vars[@]}"}" > bin/setup-build.log 2>&1; then
	tail -25 bin/setup-build.log
	fail "the build failed - its last lines are above, all of it in bin/setup-build.log"
fi
# with CUDA or not, as the Makefile decides it: CUDA=0 or 1 if given, else whether nvcc is on the PATH
cuda_built=0
if has_var CUDA; then
	for v in "${make_vars[@]}"; do [ "$v" = CUDA=1 ] && cuda_built=1; done
elif command -v nvcc >/dev/null; then
	cuda_built=1
fi
if [ $cuda_built = 1 ]; then ok "bin/hyperpac, with CUDA: the PFSS solver runs on the GPU"
else ok "bin/hyperpac, without CUDA: the PFSS solver runs on the CPU"; fi

if [ $check = 1 ]; then
	echo "   make check -j$jobs   (the tests; the log goes to bin/setup-check.log)"
	if make -j"$jobs" "${make_vars[@]+"${make_vars[@]}"}" check > bin/setup-check.log 2>&1; then
		ok "the tests passed"
	else
		tail -25 bin/setup-check.log
		fail "the tests failed - bin/setup-check.log has all of it"
	fi
fi

#-----------------------------------------------------------------------------------------------------------------------
# 4. the demo's PFSS solution
#-----------------------------------------------------------------------------------------------------------------------
step "4/4 the PFSS solution of the demo's magnetogram"
if [ -s data/PFSS/superconfig.cfg ] && grep -q . data/PFSS/superconfig.cfg; then
	ok "computed already (data/PFSS/superconfig.cfg lists it)"
	compute=no
fi
if [ $compute = ask ]; then
	if [ $cuda_built = 1 ]; then
		echo "   This build solves on the GPU: about 15 minutes. The program can do it later as well (key X in scene 2)."
		ask "compute it now?" y && compute=yes || compute=no
	else
		echo "   ${yellow}This build has no CUDA: on the CPU it takes a very long time, possibly several hours.${off}"
		echo "   The program can do it later as well, in the background (key X in scene 2)."
		ask "compute it now anyway?" n && compute=yes || compute=no
	fi
fi
if [ $compute = yes ]; then
	echo "   bin/hyperpac --compute   (Ctrl+C stops it; what is finished is kept, and the next run goes on from there)"
	(cd bin && ./hyperpac --compute) || warn "the computation did not run to its end - X in scene 2 or setup.sh again goes on"
else
	echo "   not now: scene 2 says how, and X computes it while the program runs"
fi

#-----------------------------------------------------------------------------------------------------------------------
echo
echo "${bold}Done.${off} Start the program from bin/:"
echo
echo "   cd bin && ./hyperpac"
echo
echo "   It opens with a welcome that lists the basic keys; H shows it again. ./hyperpac --help lists the options."
