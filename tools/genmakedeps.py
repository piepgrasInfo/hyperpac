#!/usr/bin/env python3
"""Regenerate the Makefile's header-dependency lists from the actual #includes.

Run from the repository root after adding or removing any #include:

    python3 tools/genmakedeps.py            # rewrite Makefile in place
    python3 tools/genmakedeps.py -o out.mk  # write elsewhere (dry run)
    python3 tools/genmakedeps.py --check    # exit 1 if the Makefile is stale

How it works
------------
Every header gets one variable holding *itself plus everything it includes*:

    H_hcVec  = ./engine/math/hcVec.h $(H_hcTime)
    H_hcTime = ./engine/hcTime.h

Make expands `=` variables lazily, so a rule only has to name the headers its
own source includes *directly* -- make walks the rest.  The header graph is
acyclic, so this yields the exact transitive closure in one line per header
instead of thousands of repeated paths.

Conditional includes (inside #ifdef) are always counted: over-approximating a
dependency list only costs an occasional extra rebuild, under-approximating it
produces stale object files.

Object rules name their target in $(DST_DIR) or in $(OBJ_DIR) -- the latter is
the project's own code, which SANITIZE=1 builds a second time into bin/asan/.
Each rule keeps the directory variable it has; only its prerequisites change.
"""
import argparse
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
MAKEFILE = os.path.join(ROOT, "Makefile")

SRC_DIRS = ("engine", "src", "extern")
# fetched by tools/fetch_external.sh, not the project's: its headers come from the include path, as a library's do
FETCHED_DIRS = (os.path.join("extern", "cspice"),)
HDR_EXT = (".h", ".cuh")

INC_RE = re.compile(r'^[ \t]*#[ \t]*include[ \t]*"([^"]*)"')
RULE_RE = re.compile(r'^\$\((DST_DIR|OBJ_DIR)\)([A-Za-z_0-9]+)\.o\s*:(.*)$')
SRC_RE = re.compile(r'(\./[\w/\.]+\.(?:cpp|cu|c))\b')
RECIPE_RE = re.compile(r'^(ifeq|ifneq|else|endif)\b')

BEGIN_MARK = "# Header dependencies  --  GENERATED, do not edit by hand."
FILES_MARK = "####### Files"


def strip_comments(text):
    """Blank out // and /* */ so commented-out includes are not picked up."""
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
    """Resolve a quoted include to a repo-relative path, or None if external."""
    for cand in (target, os.path.join(INCLUDE_DIR, target),
                 os.path.normpath(os.path.join(os.path.dirname(owner), target))):
        cand = cand.lstrip("./")
        if os.path.isfile(os.path.join(ROOT, cand)):
            return cand
    return None


def direct_includes(path):
    """Repo-local headers `path` includes directly, in order, deduplicated."""
    with open(os.path.join(ROOT, path), "r", errors="replace") as fh:
        text = strip_comments(fh.read())
    seen, out = set(), []
    for line in text.split("\n"):
        m = INC_RE.match(line)
        if not m:
            continue
        r = resolve(m.group(1), path)
        if r and r != path and r not in seen:
            seen.add(r)
            out.append(r)
    return out


def var_for(path):
    return "H_" + os.path.splitext(os.path.basename(path))[0]


def all_headers():
    hs = set()
    for base in SRC_DIRS:
        for dirpath, dirnames, filenames in os.walk(os.path.join(ROOT, base)):
            dirnames[:] = [d for d in dirnames
                           if os.path.relpath(os.path.join(dirpath, d), ROOT) not in FETCHED_DIRS]
            for f in filenames:
                if f.endswith(HDR_EXT):
                    p = os.path.relpath(os.path.join(dirpath, f), ROOT)
                    hs.add(p)
    return sorted(hs)


def wrap(prefix, items, width=100):
    if not items:
        return [prefix.rstrip()]
    lines, cur, first = [], prefix, True
    for it in items:
        if not first and len(cur) + len(it) + 1 > width:
            lines.append(cur + " \\")
            cur = "\t\t" + it
        else:
            cur = cur + ("" if first else " ") + it
        first = False
    lines.append(cur)
    return lines


def header_block(headers, deps):
    """Header variables, emitted in topological order for readability."""
    order, mark = [], {}

    def visit(h):
        if mark.get(h) == 2:
            return
        mark[h] = 1
        for d in deps.get(h, ()):
            if mark.get(d) != 1:      # a cycle would be a bug, not a crash
                visit(d)
        mark[h] = 2
        order.append(h)

    for h in headers:
        visit(h)

    out = ["#" * 71,
           BEGIN_MARK,
           "#",
           "# H_<header> = the header itself + everything it pulls in.  Rules below",
           "# list only what their source includes *directly*; make expands the rest.",
           "# Regenerate after changing any #include:  python3 tools/genmakedeps.py",
           "#" * 71,
           ""]
    for h in order:
        items = ["./" + h] + ["$(%s)" % var_for(d) for d in deps[h]]
        out += wrap("%-28s= " % var_for(h), items)
    out.append("")
    return out


def rewrite_rules(lines):
    out, i, n, count = [], 0, len(lines), 0
    while i < n:
        m = RULE_RE.match(lines[i])
        if not m:
            out.append(lines[i])
            i += 1
            continue
        objdir, obj = m.group(1), m.group(2)
        j = i
        while lines[j].rstrip().endswith("\\") and j + 1 < n:
            j += 1
        k = j + 1
        recipe = []
        while k < n and (lines[k].startswith("\t") or RECIPE_RE.match(lines[k])):
            recipe.append(lines[k])
            k += 1
        srcs = []
        for r in recipe:
            srcs += SRC_RE.findall(r)
        if not srcs:
            out.append(lines[i])
            i += 1
            continue
        src = srcs[0]
        prereq = [src] + ["$(%s)" % var_for(d)
                          for d in direct_includes(src.lstrip("./"))]
        out += wrap("$(%s)%s.o: " % (objdir, obj), prereq)
        out += recipe
        count += 1
        i = k
    return out, count


def generate():
    with open(MAKEFILE) as fh:
        lines = fh.read().split("\n")

    if any(BEGIN_MARK in l for l in lines):          # drop the previous block
        a = next(i for i, l in enumerate(lines) if BEGIN_MARK in l) - 1
        b = next(i for i, l in enumerate(lines)
                 if i > a and l.startswith(FILES_MARK))
        lines = lines[:a] + lines[b:]

    headers = all_headers()
    deps = {h: direct_includes(h) for h in headers}

    out, count = rewrite_rules(lines)
    idx = next(i for i, l in enumerate(out) if l.startswith(FILES_MARK))
    out = out[:idx] + header_block(headers, deps) + out[idx:]
    return "\n".join(out), count, len(headers)


def main():
    ap = argparse.ArgumentParser(description=__doc__,
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("-o", "--output", help="write here instead of ./Makefile")
    ap.add_argument("--check", action="store_true",
                    help="exit 1 if the Makefile is out of date, write nothing")
    args = ap.parse_args()

    text, rules, headers = generate()

    if args.check:
        with open(MAKEFILE) as fh:
            stale = fh.read() != text
        print("Makefile is %s" % ("STALE - run tools/genmakedeps.py" if stale
                                  else "up to date"))
        return 1 if stale else 0

    dest = args.output or MAKEFILE
    with open(dest, "w") as fh:
        fh.write(text)
    print("%s: %d object rules, %d header variables" % (dest, rules, headers))
    return 0


if __name__ == "__main__":
    sys.exit(main())
