#!/usr/bin/env python3
"""The atoms and bonds of a MoG or CSSR file, by atom name and position
(not number), so that files whose atoms are numbered differently can be
compared:

    bonds.py FILE.mog|FILE.cssr

prints "ATOM name x y z" for each atom, in order, then "BOND a | b" for
each bond, sorted (each bond once). Coordinates are rounded to 2 places.
"""
import sys


def key(name, x, y, z):
    return "%-4s %.2f %.2f %.2f" % (name, float(x), float(y), float(z))


def mog(lines):
    # 2 header lines, then x y z (8 columns each), 4 links (5 columns
    # each, offsets to other atoms), atom name, ...; version 2 (a first
    # line "VERSION 2.0", or "VERSION mog2" as at first) has 8 links
    atoms, links, n = [], [], 4
    if lines and lines[0].startswith("VERSION"):
        assert lines[0].split()[1] in ("2.0", "mog2"), lines[0]
        lines, n = lines[1:], 8
    for line in lines[2:]:
        if not line.strip():
            continue
        x, y, z = line[0:8], line[8:16], line[16:24]
        offs = [int(line[24 + 5 * i:29 + 5 * i]) for i in range(n)]
        atoms.append(key(line[24 + 5 * n:].split()[0], x, y, z))
        links.append([len(atoms) - 1 + o for o in offs if o])
    return atoms, links


def cssr(lines):
    # 4 header lines, then number, name, x, y, z, 8 links (atom numbers),
    # charge, group
    atoms, links, number = [], [], {}
    rows = [l.split() for l in lines[4:] if l.strip()]
    for i, f in enumerate(rows):
        number[int(f[0])] = i
        atoms.append(key(f[1], f[2], f[3], f[4]))
    for f in rows:
        links.append([number[int(n)] for n in f[5:13] if int(n)])
    return atoms, links


def main():
    lines = open(sys.argv[1]).read().splitlines()
    atoms, links = (cssr if sys.argv[1].endswith(".cssr") else mog)(lines)
    bonds = set()
    for i, ls in enumerate(links):
        for j in ls:
            bonds.add(" | ".join(sorted((atoms[i], atoms[j]))))
    for a in atoms:
        print("ATOM", a)
    for b in sorted(bonds):
        print("BOND", b)


main()
