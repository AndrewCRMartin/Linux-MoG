#!/usr/bin/env python3
"""Render MoG's icon (mog.svg, mog-small.svg) to the PNGs a Linux desktop
uses, in the freedesktop hicolor layout beside this script:

    hicolor/NxN/apps/mog.png    N = 16, 22, 24, 32 (from mog-small.svg:
                                taskbars, menus) and 48, 64, 128, 256
                                (from mog.svg: launchers, the desktop)
    hicolor/scalable/apps/mog.svg

Needs GdkPixbuf with its SVG loader (librsvg), through PyGObject. Run
again after changing either SVG; the PNGs are kept in git.
"""
import os
import shutil

import gi
gi.require_version('GdkPixbuf', '2.0')
from gi.repository import GdkPixbuf  # noqa: E402

HERE = os.path.dirname(os.path.abspath(__file__))
SMALL = [16, 22, 24, 32]
LARGE = [48, 64, 128, 256]

for size in SMALL + LARGE:
    svg = os.path.join(HERE, 'mog-small.svg' if size in SMALL else 'mog.svg')
    out = os.path.join(HERE, 'hicolor', '%dx%d' % (size, size), 'apps')
    os.makedirs(out, exist_ok=True)
    pb = GdkPixbuf.Pixbuf.new_from_file_at_size(svg, size, size)
    pb.savev(os.path.join(out, 'mog.png'), 'png', ['compression'], ['9'])
    print(os.path.join(out, 'mog.png'))
out = os.path.join(HERE, 'hicolor', 'scalable', 'apps')
os.makedirs(out, exist_ok=True)
shutil.copyfile(os.path.join(HERE, 'mog.svg'), os.path.join(out, 'mog.svg'))
print(os.path.join(out, 'mog.svg'))
