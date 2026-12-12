#!/usr/bin/env python3
"""Emit Graphviz dependency graphs for hyperpac.

    python3 tools/gendepgraph.py

writes, into refactor/:
    dependency-modules.dot   module -> module, edges weighted by include count
    dependency-files.dot     file  -> file, clustered by module

Render with, e.g.:
    dot  -Tsvg refactor/dependency-modules.dot -o modules.svg
    fdp  -Tsvg refactor/dependency-files.dot   -o files.svg
"""
import collections
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUTDIR = os.path.join(ROOT, "refactor")

# --------------------------------------------------------------- module map
MODULES = [
    ("math", "Math", "#4C78A8", [
        "engine/math/hcVec", "engine/math/hcVecConstants", "engine/math/hcMatrix", "engine/hcQuaternion",
        "engine/math/hcLine", "engine/math/hcPlane", "engine/math/hcCircle",
        "engine/math/hcHline", "engine/math/hcSphere", "engine/math/hcCylinder",
        "engine/math/hcRectangle", "engine/math/hcCoordTransform", "engine/spice",
        "engine/math/hcFunction", "extern/hcCore/engine/math/hcGraph", "engine/math/hcMath"]),
    ("core", "Core / Utility", "#54A24B", [
        "extern/hcCore/engine/hcConstants", "extern/hcCore/engine/hcTools", "extern/hcCore/engine/hcTime",
        "extern/hcCore/engine/hcSink", "extern/hcCore/engine/hcSet", "extern/hcCore/engine/hcSortedList",
        "engine/hcWindowState", "engine/hcHostDevice", "engine/hcProgress"]),
    ("solar", "Solar physics", "#F2B701", [
        "src/solarRotation"]),
    ("image", "Imaging", "#72B7B2", [
        "engine/hcImage", "engine/hcImageFITS", "engine/imageStatistics"]),
    ("scenegraph", "Scene Graph", "#EECA3B", [
        "engine/hcDObject2D", "engine/hcDObject3D", "engine/hcDObject4D",
        "engine/hcDObjectND", "engine/hcDFragment2D", "engine/hcDFragment3D",
        "engine/hcDFragment4D", "engine/hcDFragment5D", "engine/hcDFragmentND", "engine/hcScene2D",
        "engine/hcScene3D", "engine/hcSceneND", "engine/hcDrawOptions",
        "engine/hcVecVertexData"]),
    ("render", "Rendering / GL", "#F58518", [
        "engine/hcCamera", "engine/hcProjection", "engine/hcLightSource",
        "engine/shaders", "engine/drawfunc", "engine/textureContainer",
        "engine/fonthandler", "engine/input", "engine/glDebug"]),
    ("ui", "UI / Application", "#E45756", [
        "engine/hcMenu", "engine/overlay", "engine/application", "engine/applicationManager",
        "engine/hcEngine", "engine/commandLine"]),
    ("world", "World / Bodies", "#B279A2", [
        "engine/hcSSObjects", "engine/hcStarSystem", "engine/hcSpacecraft",
        "engine/hcTrajectory", "engine/hcOrbit"]),
    ("physics", "Physics / Rig", "#9D755D", [
        "engine/physicsWrapper", "engine/hcNode", "engine/skeleton", "extern/hcCore/engine/hcCSP",
        "engine/testEnv",
        "engine/cuda_testEnv"]),
    ("grid", "Grids", "#7970B3", [
        "src/grids", "src/ellipticalGrid", "src/cuda_grids", "src/cuda_interface"]),
    ("pfss", "PFSS Model", "#2E75B6", [
        "src/pfss", "src/pfssSolution", "src/pfssSolution_batches",
        "src/pfssSolutionInfo", "src/laplaceSolver", "src/cuda_laplaceSolver",
        "src/sourceSurfShape", "src/DPFSSsolution"]),
    ("magfield", "Magnetic Field", "#C44E52", [
        "src/magline", "src/magMapping", "src/DMagline", "src/DMagMapping",
        "src/helioMagfield", "src/interpMagField", "src/synPhotMagfield",
        "src/visMagfield", "src/fluxtube"]),
    ("delaunay", "Delaunay", "#8C8C8C", [
        "src/delaunayTriangulationSpherical", "src/delaunayTriangulationUtils",
        "src/delaunayVertex", "src/delaunayStereographic", "src/wrTriangle"]),
    ("obs", "Observations", "#BAB0AC", [
        "src/instrument", "src/instrumentsACE", "src/instrumentsSTEREO",
        "src/instrumentsUlysses", "src/carRotInfo", "src/footpointData",
        "src/swregimes", "src/euv", "src/flares",
        "src/XuBorovskyCompare", "src/filenames", "src/enum"]),
    ("extern", "Third party", "#D3D3D3", [
        "extern/soil/SOIL", "extern/soil/image_DXT", "extern/soil/image_helper",
        "extern/soil/stb_image_aug", "extern/soil/stbi_DDS_aug",
        "extern/soil/stbi_DDS_aug_c", "extern/triangle/triangle"]),
    ("main", "Entry point", "#333333", ["main"]),
]

STEM2MOD = {s: k for k, t, c, stems in MODULES for s in stems}
TITLE = {k: t for k, t, c, s in MODULES}
COLOR = {k: c for k, t, c, s in MODULES}
ORDER = [k for k, t, c, s in MODULES]

# The order the matrix is drawn in: a layering chosen by hand so that most edges point
# down it. An edge that points up is a layering violation and the page lists it as one.
# This is deliberately NOT the declaration order of MODULES above.
LAYER_ORDER = ["extern", "core", "math", "solar", "image", "render", "scenegraph", "physics",
               "world", "ui", "grid", "obs", "pfss", "delaunay", "magfield", "main"]

DESC = {
    "extern":     "SOIL, triangle, cspice",
    "core":       "constants, tools, time, containers, the window's state",
    "math":       "engine/math/ + quaternion: vectors, matrices, primitives, transforms",
    "solar":      "the Sun's rotation and Parker-spiral back-mapping, split out of hcTools",
    "image":      "in-memory images and FITS I/O",
    "render":     "camera, projection, lights, shaders, textures, fonts, draw loop",
    "scenegraph": "drawable objects, fragments, scenes, draw options, VBO data",
    "physics":    "bullet wrapper, node/skeleton rig, CSP, items, crafting, test env",
    "world":      "solar-system objects, star system, spacecraft, orbits, trajectories",
    "ui":         "menus, overlay, application containers, engine entry",
    "grid":       "spherical / elliptical computation grids (host + device)",
    "obs":        "instruments, spacecraft data, SPICE, Carrington rotations, EUV",
    "pfss":       "PFSS solution, Laplace solver, source surface, batches",
    "delaunay":   "spherical Delaunay triangulation and the triangle wrapper",
    "magfield":   "field lines, mapping, photospheric / heliospheric fields, flux tubes",
    "main":       "program entry / scenario selection",
}

INC_RE = re.compile(r'^[ \t]*#[ \t]*include[ \t]*"([^"]*)"')


def strip_comments(text):
    out, i, n = [], 0, len(text)
    while i < n:
        c = text[i]
        if c == "/" and i + 1 < n:
            if text[i + 1] == "/":
                j = text.find("\n", i)
                if j < 0:
                    break
                out.append("\n" * text.count("\n", i, j))
                i = j
                continue
            if text[i + 1] == "*":
                j = text.find("*/", i + 2)
                if j < 0:
                    break
                out.append("\n" * text.count("\n", i, j))
                i = j + 2
                continue
        out.append(c)
        i += 1
    return "".join(out)


# hcCore, a git subtree, is on the include path (-I./extern/hcCore): "engine/hcTools.h" resolves there
INCLUDE_DIR = "extern/hcCore"


def resolve(target, owner):
    for cand in (target, os.path.join(INCLUDE_DIR, target),
                 os.path.normpath(os.path.join(os.path.dirname(owner), target))):
        cand = cand.lstrip("./")
        if os.path.isfile(os.path.join(ROOT, cand)):
            return cand
    return None


def source_files():
    out = []
    for base in ("engine", "src", "extern"):
        for dp, dn, fn in os.walk(os.path.join(ROOT, base)):
            # extern/cspice is fetched by tools/fetch_external.sh, not the project's
            dn[:] = [d for d in dn if os.path.relpath(os.path.join(dp, d), ROOT) != os.path.join("extern", "cspice")]
            for f in sorted(fn):
                if f.endswith((".cpp", ".h", ".cu", ".c")):
                    out.append(os.path.relpath(os.path.join(dp, f), ROOT))
    out.append("main.cpp")
    return sorted(out)


def unit_graph():
    """stem -> stem edges, weighted by how many files carry them."""
    edges = collections.Counter()
    for f in source_files():
        u = os.path.splitext(f)[0]
        with open(os.path.join(ROOT, f), errors="replace") as fh:
            text = strip_comments(fh.read())
        for line in text.split("\n"):
            m = INC_RE.match(line)
            if not m:
                continue
            r = resolve(m.group(1), f)
            if not r:
                continue
            v = os.path.splitext(r)[0]
            if v != u:
                edges[(u, v)] += 1
    return edges


def main():
    os.makedirs(OUTDIR, exist_ok=True)
    edges = unit_graph()

    mod = collections.Counter()
    for (u, v), w in edges.items():
        a, b = STEM2MOD.get(u), STEM2MOD.get(v)
        if a and b and a != b:
            mod[(a, b)] += 1

    members = collections.defaultdict(list)
    for u in {u for e in edges for u in e}:
        m = STEM2MOD.get(u)
        if m:
            members[m].append(u)

    # ---- module graph
    p = os.path.join(OUTDIR, "dependency-modules.dot")
    with open(p, "w") as fh:
        fh.write('digraph hyperpac_modules {\n'
                 '  rankdir=BT;\n  splines=true;  overlap=false;\n'
                 '  node [shape=box style="rounded,filled" fontname="Helvetica"'
                 ' fontsize=11 color="#00000000"];\n'
                 '  edge [fontname="Helvetica" fontsize=8 color="#00000066"];\n\n')
        for k in ORDER:
            fh.write('  %s [label="%s\\n%d units" fillcolor="%s" fontcolor=white];\n'
                     % (k, TITLE[k], len(members[k]), COLOR[k]))
        fh.write("\n")
        for (a, b), w in sorted(mod.items(), key=lambda x: -x[1]):
            fh.write('  %s -> %s [label="%d" penwidth=%.1f];\n'
                     % (a, b, w, min(1 + w / 6.0, 5)))
        fh.write("}\n")
    print("wrote", os.path.relpath(p, ROOT), "-", len(mod), "module edges")

    # ---- file graph
    p = os.path.join(OUTDIR, "dependency-files.dot")
    with open(p, "w") as fh:
        fh.write('digraph hyperpac_files {\n'
                 '  rankdir=BT;  splines=true;  overlap=false;  compound=true;\n'
                 '  node [shape=box style="rounded,filled" fontname="Helvetica"'
                 ' fontsize=9 color="#00000000" fontcolor=white];\n'
                 '  edge [color="#00000033"];\n\n')
        for k in ORDER:
            fh.write('  subgraph cluster_%s {\n    label="%s";'
                     '  style=rounded;  color="%s";\n' % (k, TITLE[k], COLOR[k]))
            for u in sorted(members[k]):
                fh.write('    "%s" [label="%s" fillcolor="%s"];\n'
                         % (u, os.path.basename(u), COLOR[k]))
            fh.write("  }\n")
        fh.write("\n")
        for (u, v) in sorted(edges):
            if STEM2MOD.get(u) and STEM2MOD.get(v):
                fh.write('  "%s" -> "%s";\n' % (u, v))
        fh.write("}\n")
    print("wrote", os.path.relpath(p, ROOT), "-", len(edges), "file edges")

    # ---- the data the HTML map draws itself from
    write_map_data(edges, members)
    return 0


def unit_loc(stem):
    """lines in every file belonging to one unit stem (.h + .cpp + .cu + .c)"""
    total = 0
    for ext in (".h", ".cpp", ".cu", ".c"):
        f = os.path.join(ROOT, stem + ext)
        if os.path.isfile(f):
            with open(f, errors="replace") as fh:
                total += sum(1 for _ in fh)
    return total


def write_map_data(edges, members):
    """Refresh the JSON block that refactor/dependency-map.html renders.

    The page is otherwise hand-written; only the <script id="data"> payload is
    generated, so re-running this keeps the prose and the styling intact.
    """
    import json

    rank = {k: i for i, k in enumerate(LAYER_ORDER)}
    missing = [k for k in ORDER if k not in rank]
    if missing:
        raise SystemExit("LAYER_ORDER is missing module(s): %s" % ", ".join(missing))

    modules = []
    for k in LAYER_ORDER:
        units = sorted(members.get(k, []))
        modules.append({"key": k, "title": TITLE[k], "desc": DESC.get(k, ""),
                        "units": units, "n": len(units),
                        "loc": sum(unit_loc(u) for u in units)})

    cells, down, up = {}, 0, 0
    for (u, v) in sorted(edges):
        a, b = STEM2MOD.get(u), STEM2MOD.get(v)
        if not a or not b or a == b:
            continue
        cell = cells.setdefault("%s>%s" % (a, b), {"w": 0, "edges": []})
        cell["w"] += 1
        cell["edges"].append([u, v])
        if rank[a] < rank[b]:   up += 1
        else:                   down += 1

    violations = sorted(
        ({"from": key.split(">")[0], "to": key.split(">")[1],
          "w": c["w"], "edges": c["edges"]}
         for key, c in cells.items() if rank[key.split(">")[0]] < rank[key.split(">")[1]]),
        key=lambda v: (-v["w"], v["from"], v["to"]))

    # the largest strongly-connected component of the module graph, by Tarjan
    adj = collections.defaultdict(set)
    for key in cells:
        a, b = key.split(">")
        adj[a].add(b)
    index, stack, on, idx, low, best = [0], [], set(), {}, {}, 0
    def visit(v):
        nonlocal best
        idx[v] = low[v] = index[0]; index[0] += 1
        stack.append(v); on.add(v)
        for w in adj[v]:
            if w not in idx:   visit(w); low[v] = min(low[v], low[w])
            elif w in on:      low[v] = min(low[v], idx[w])
        if low[v] == idx[v]:
            size = 0
            while True:
                w = stack.pop(); on.discard(w); size += 1
                if w == v: break
            best = max(best, size)
    for k in LAYER_ORDER:
        if k not in idx: visit(k)

    src2eng = sum(1 for (u, v) in edges if u.startswith("src/") and v.startswith("engine/"))
    eng2src = sum(1 for (u, v) in edges if u.startswith("engine/") and v.startswith("src/"))

    import datetime
    import subprocess
    try:
        head = subprocess.run(["git", "-C", ROOT, "rev-parse", "--short", "HEAD"], capture_output=True,
                              text=True, check=True).stdout.strip()
    except (OSError, subprocess.CalledProcessError):
        head = "?"
    data = {"order": LAYER_ORDER, "modules": modules, "cells": cells,
            "violations": violations, "down": down, "up": up,
            "scc": best, "srcToEngine": src2eng, "engineToSrc": eng2src,
            "generated": datetime.date.today().isoformat(), "head": head}
    payload = json.dumps(data, separators=(",", ":"), ensure_ascii=False)

    p = os.path.join(OUTDIR, "dependency-map.html")
    if not os.path.isfile(p):
        print("skipped dependency-map.html - not there")
        return
    html = open(p, encoding="utf-8").read()
    marker = '<script type="application/json" id="data">'
    i = html.index(marker) + len(marker)
    j = html.index("</script>", i)
    open(p, "w", encoding="utf-8").write(html[:i] + payload + html[j:])
    print("wrote", os.path.relpath(p, ROOT), "-", len(cells), "cells,",
          len(violations), "violations,", down, "down /", up, "up")
    return 0


if __name__ == "__main__":
    sys.exit(main())
