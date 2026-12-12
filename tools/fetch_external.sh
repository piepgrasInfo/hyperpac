#!/bin/bash
# fetch_external.sh - downloads what hyperpac needs but does not redistribute (THIRD_PARTY.md says why, item by item)
#
#   tools/fetch_external.sh cspice              NAIF's CSPICE toolkit -> extern/cspice/ and extern/cspice.a  (~43 MB)
#   tools/fetch_external.sh kernels             SPICE kernels -> data/kernels/: leap seconds, planetary constants,
#                                               the DE430 ephemeris (114 MB), heliospheric frames
#   tools/fetch_external.sh textures            planet textures (Solar System Scope, CC BY 4.0; Pluto: NASA's New Horizons
#                                               map) -> data/starSystem0/textures/
#   tools/fetch_external.sh magnetogram <obs> <CR> [<CR> ...]
#                                               photospheric synoptic maps -> data/PFSS/input/
#                                               <obs>: wso | mdi | hmi | kpvt | gong   (documentation/data.md)
#   tools/fetch_external.sh demo                cspice, kernels, textures and the MDI map of Carrington rotation 2066
#
# Files already present are kept. Nothing needs an account. Acknowledge the data's providers as THIRD_PARTY.md and
# documentation/data.md say when you publish results made with it.
set -euo pipefail
ROOT=$(cd "$(dirname "$0")/.." && pwd)
DATA=${HYPERPAC_DATA:-$ROOT/data}

# on a terminal curl draws a progress bar - the DE430 ephemeris takes minutes; in a log it stays quiet
if [ -t 2 ]; then PROGRESS=(--progress-bar); else PROGRESS=(--silent --show-error); fi

fetch()     # fetch <url> <file>: downloaded unless the file exists, through a .part file that a second try continues
{
	local url=$1 file=$2
	if [ -s "$file" ]; then echo "have   $file"; return 0; fi
	mkdir -p "$(dirname "$file")"
	echo "fetch  $url"
	if ! curl -fL "${PROGRESS[@]}" --retry 3 --connect-timeout 30 -C - -o "$file.part" "$url"; then
		echo "failed $url (run again to continue the download)" >&2; return 1
	fi
	mv "$file.part" "$file"
}

fetch_jpeg()    # fetch <url> <file>, kept only if it is a JPEG: a moved page can answer 200 with HTML
{
	local url=$1 file=$2
	if [ -s "$file" ]; then echo "have   $file"; return 0; fi
	fetch "$url" "$file" || return 1
	if [ "$(head -c 3 "$file" | od -An -tx1 | tr -d ' \n')" != ffd8ff ]; then
		rm -f "$file"; echo "failed $url: what came is not a JPEG image" >&2; return 1
	fi
}

cspice()
{
	local tarball=$ROOT/extern/cspice.tar.Z
	if [ -s "$ROOT/extern/cspice.a" ] && [ -d "$ROOT/extern/cspice/include" ]; then echo "have   extern/cspice"; return 0; fi
	fetch https://naif.jpl.nasa.gov/pub/naif/toolkit//C/PC_Linux_GCC_64bit/packages/cspice.tar.Z "$tarball"
	gzip -dc "$tarball" | tar -x -C "$ROOT/extern"				# -> extern/cspice/{include,lib,...}
	cp "$ROOT/extern/cspice/lib/cspice.a" "$ROOT/extern/cspice.a"	# the Makefile links -l:cspice.a from extern/
	rm -f "$tarball"
	echo "CSPICE in extern/cspice (headers) and extern/cspice.a"
}

kernels()
{
	local naif=https://naif.jpl.nasa.gov/pub/naif/generic_kernels
	fetch $naif/lsk/latest_leapseconds.tls  "$DATA/kernels/latest_leapseconds.tls"
	fetch $naif/pck/pck00010.tpc            "$DATA/kernels/pck00010.tpc"
	fetch $naif/spk/planets/de430.bsp       "$DATA/kernels/de430.bsp"
	fetch https://soho.nascom.nasa.gov/solarsoft/packages/sunspice/data/heliospheric.tf "$DATA/kernels/heliospheric.tf"
}

textures()
{
	local sss=https://www.solarsystemscope.com/textures/download
	local dir=$DATA/starSystem0/textures
	fetch_jpeg $sss/2k_sun.jpg            "$dir/sun.jpg"
	fetch_jpeg $sss/2k_mercury.jpg        "$dir/mercury.jpg"
	fetch_jpeg $sss/2k_venus_surface.jpg  "$dir/venus.jpg"
	fetch_jpeg $sss/2k_earth_daymap.jpg   "$dir/earth.jpg"
	fetch_jpeg $sss/2k_mars.jpg           "$dir/mars.jpg"
	fetch_jpeg $sss/2k_jupiter.jpg        "$dir/jupiter.jpg"
	fetch_jpeg $sss/2k_saturn.jpg         "$dir/saturn.jpg"
	fetch_jpeg $sss/2k_uranus.jpg         "$dir/uranus.jpg"
	fetch_jpeg $sss/2k_neptune.jpg        "$dir/neptune.jpg"
	# Pluto: Solar System Scope has none. NASA's global colour map from New Horizons (NASA/JHUAPL/SwRI), in the
	# 1280 x 640 rendition - the full map is a progressive JPEG, which the program's image loader does not read
	local nasa=https://assets.science.nasa.gov/content/dam/science/psd/solar/2023/09/p/l
	fetch_jpeg "$nasa/pluto_color_mapmosaic.jpg/jcr:content/renditions/cq5dam.web.1280.1280.jpeg" "$dir/pluto.jpg"
}

magnetogram()   # magnetogram <obs> <CR>...
{
	local obs=${1:?observatory: wso | mdi | hmi | kpvt | gong}; shift
	local dir=$DATA/PFSS/input
	[ $# -gt 0 ] || { echo "give one or more Carrington rotations"; return 1; }
	for cr in "$@"; do
		case $obs in
		wso)  fetch "http://wso.stanford.edu/synoptic/WSO.$cr.F.txt" "$dir/WSO.$cr.F.txt" ;;
		mdi)  fetch "http://soi.stanford.edu/magnetic/synoptic/carrot/M/$cr/synop_Ml_0.$cr.fits" "$dir/synop_Ml_0.$cr.fits" ;;
		hmi)  fetch "https://jsoc1.stanford.edu/data/hmi/synoptic/hmi.Synoptic_Ml.$cr.fits" "$dir/hmi.Synoptic_Ml.$cr.fits" ;;
		kpvt) [ "$cr" -ge 1625 ] && [ "$cr" -le 2007 ] || { echo "KPVT covers CR 1625-2007 only"; return 1; }
		      fetch "https://nispdata.nso.edu/ftp/kpvt/synoptic/mag/m${cr}f.fits" "$dir/m${cr}f.fits" ;;
		gong) gong "$cr" "$dir" ;;
		*)    echo "unknown observatory '$obs': wso | mdi | hmi | kpvt | gong"; return 1 ;;
		esac
	done
}

# GONG's integral rotation map is named after the time it was made, which only its archive's listing tells: the
# month folders are searched for the rotation's file, newest first, from the rotation's approximate start on
gong()
{
	local cr=$1 dir=$2 base=https://gong2.nso.edu/oQR/mqs
	if ls "$dir"/mrmqs*c${cr}_000.fits >/dev/null 2>&1; then echo "have   GONG CR $cr"; return 0; fi
	# a rotation is 27.2753 days; CR 1 began 1853-11-09: the rotation's end month and the one after it
	local start=$(( (cr - 1) * 272753 / 10000 ))
	local end_days=$(( start + 28 ))
	for offset in 0 31; do
		local month=$(date -u -d "1853-11-09 + $(( end_days + offset )) days" +%Y%m)
		local listing
		listing=$(curl -fsL --connect-timeout 30 "$base/$month/" || true)
		for day in $(echo "$listing" | grep -oE "mrmqs[0-9]{6}/" | sort -u -r); do
			local file
			file=$(curl -fsL --connect-timeout 30 "$base/$month/$day" | grep -oE "mrmqs[0-9]{6}t[0-9]{4}c${cr}_000\.fits\.gz" | head -1 || true)
			if [ -n "$file" ]; then
				fetch "$base/$month/$day$file" "$dir/$file"
				gzip -df "$dir/$file"						# the loader reads _000.fits
				return 0
			fi
		done
	done
	echo "no GONG map of CR $cr found under $base" >&2; return 1
}

case ${1:-} in
	cspice)       cspice ;;
	kernels)      kernels ;;
	textures)     textures ;;
	magnetogram)  shift; magnetogram "$@" ;;
	demo)         cspice; kernels; textures; magnetogram mdi 2066 ;;
	*)            sed -n '2,15p' "$0"; exit 1 ;;
esac
