#!/usr/bin/env python3
"""Write compile_commands.json for clangd (and any other clang tool) from the Makefile's own commands.

Run from anywhere, after adding a source file or changing the Makefile's flags:

    python3 tools/compile_commands.py            # write compile_commands.json in the repository root
    python3 tools/compile_commands.py -o out.json

How it works
------------
`make -n -B all test` prints every compile command the build would run, without running any; each one
naming a source file becomes an entry. No build, no `bear`, and the tests are included.

Commands are kept as the build runs them, with two exceptions clang cannot take as they are:

* nvcc (the CUDA sources, and the .cpp files the Makefile compiles as CUDA): its options are not clang's.
  The entry becomes clang's own CUDA mode with the same -D, -I and -isystem, C++20 like the rest, and
  sm_75 (CUDA 13's default architecture) -- enough to parse, which is all an editor needs.
* a C file compiled with a C++ -std= (the Makefile passes CXXFLAGS to cc for triangle.c): the -std= goes.

The output holds absolute paths and is not committed (.gitignore).
"""
import argparse
import json
import os
import re
import shlex
import shutil
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

COMPILERS = {"g++", "gcc", "cc", "c++", "clang", "clang++", "nvcc"}
SOURCE_RE = re.compile(r"\.(cpp|cc|cxx|c|cu)$")
CUDA_ARCH = "sm_75"


def make_commands():
    """The compile commands `make -n -B all test` prints, one list of arguments each."""
    out = subprocess.run(["make", "-n", "-B", "all", "test"], cwd=ROOT, capture_output=True, text=True)
    if out.returncode != 0:
        sys.exit("make -n failed:\n" + out.stderr)
    for line in out.stdout.replace("\\\n", " ").splitlines():
        try:
            args = shlex.split(line)
        except ValueError:
            continue
        if args and os.path.basename(args[0]) in COMPILERS and "-c" in args:
            yield args


def cuda_path(nvcc):
    """The CUDA installation an nvcc belongs to (<prefix>/bin/nvcc)."""
    found = shutil.which(nvcc) or nvcc
    return os.path.dirname(os.path.dirname(os.path.realpath(found)))


def as_clang_cuda(args, source):
    """An nvcc command as clang's CUDA mode: the defines and include paths kept, nvcc's own options dropped."""
    kept = []
    i = 1
    while i < len(args):
        a = args[i]
        if a in ("-D", "-I", "-isystem") and i + 1 < len(args):
            kept += [a, args[i + 1]]
            i += 2
            continue
        if a.startswith(("-D", "-I", "-isystem")):
            kept.append(a)
        i += 1
    return (["clang++", "-x", "cuda", "--cuda-path=" + cuda_path(args[0]), "--cuda-gpu-arch=" + CUDA_ARCH,
             "--no-cuda-version-check", "-std=c++20"] + kept + ["-c", source])


def entry(args):
    sources = [a for a in args[1:] if SOURCE_RE.search(a)]
    if len(sources) != 1:
        return None
    source = sources[0]
    if os.path.basename(args[0]) == "nvcc":
        args = as_clang_cuda(args, source)
    elif source.endswith(".c"):
        args = [a for a in args if not a.startswith("-std=c++")]
    return {"directory": ROOT, "file": os.path.normpath(source), "arguments": args}


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    parser.add_argument("-o", "--output", default=os.path.join(ROOT, "compile_commands.json"))
    options = parser.parse_args()

    entries = {}
    for args in make_commands():
        e = entry(args)
        if e:
            entries[e["file"]] = e          # a file compiled twice: the last command wins
    with open(options.output, "w") as out:
        json.dump(sorted(entries.values(), key=lambda e: e["file"]), out, indent=1)
        out.write("\n")
    print(f"{options.output}: {len(entries)} entries")


if __name__ == "__main__":
    main()
