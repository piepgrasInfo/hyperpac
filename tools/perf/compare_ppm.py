#!/usr/bin/env python3
"""compare_ppm.py <a.ppm> <b.ppm>: identical, or how many pixels differ and by how much (the largest channel's
difference, 0-255): the median and the maximum. The turning objects of scene 1 differ by the animation's moment."""
import statistics
import sys


def pixels(path):
    data = open(path, 'rb').read()
    magic, width, height, _maxval, _ = data.split(maxsplit=4)
    assert magic == b'P6', f'{path}: not a binary PPM'
    size = int(width) * int(height) * 3
    return int(width), int(height), data[len(data) - size:]


def main():
    wa, ha, a = pixels(sys.argv[1])
    wb, hb, b = pixels(sys.argv[2])
    if (wa, ha) != (wb, hb):
        print(f'different sizes: {wa} x {ha} and {wb} x {hb}')
        return 2
    if a == b:
        print('identical')
        return 0
    diffs = [max(abs(a[i] - b[i]), abs(a[i + 1] - b[i + 1]), abs(a[i + 2] - b[i + 2])) for i in range(0, len(a), 3)]
    differing = [d for d in diffs if d]
    print(f'{len(differing)} of {len(diffs)} pixels differ; median {statistics.median(differing)}, max {max(differing)}')
    return 1


if __name__ == '__main__':
    sys.exit(main())
