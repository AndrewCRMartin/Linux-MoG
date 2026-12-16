#!/usr/bin/env python3
"""A version 2 MoG file as version 1 (the old format), to compare it with
one written before version 2 came in:

    mog1.py FILE.mog

Version 2 starts with a line "VERSION 2.0" ("VERSION mog2" at first) and has 8 connection columns
(5 characters each, after x, y and z, 8 each) where version 1 has 4.
Version 2 then has, in fixed columns, the optional insertion code
(column 81) and chain (column 83) after the residue number (75-79);
version 1 has the chain only, "0" when blank, as its last column.
Prints the file without the VERSION line and the last 4 connection
columns, and with version 1's chain; fails (exit 1) if FILE is not
version 2 or uses those columns. A version 1 FILE is printed as it is.
"""
import sys

lines = open(sys.argv[1]).read().splitlines(True)
if not lines or not lines[0].startswith("VERSION"):
    sys.stdout.write("".join(lines))
    sys.exit(0)
if lines[0].split()[1:] not in (["2.0"], ["mog2"]):
    sys.exit("%s: %s" % (sys.argv[1], lines[0].strip()))
out = lines[1:3]
for line in lines[3:]:
    extra = line[44:64]
    if line.strip() and extra.split() != ["0"] * 4:
        sys.exit("%s: more than 4 connections: %s" % (sys.argv[1], line))
    if not line.strip():
        out.append(line)
        continue
    body = line.rstrip("\n")
    chain = body[82] if len(body) > 82 and body[82] != " " else "0"
    out.append(body[:44] + body[64:79] + " " + chain + "\n")
sys.stdout.write("".join(out))
