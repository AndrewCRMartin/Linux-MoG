# Building and installing MoGLi on Linux

MoGLi and its companion programs are built as GTK3 desktop programs:
`bin/mogli`, `bin/convert`, `bin/unconvert` and `bin/cpk`. The 1991-94 code
still makes some AmigaOS calls (files, memory, messages); a small
compatibility layer in `src/shim` does them on Linux. The build
directory is `src/build`.

## Requirements

- A C compiler (GCC; tested with GCC 13) and CMake 3.18 or later.
- GTK3 development files, libepoxy (for the OpenGL display; GTK3's
  development files bring it) and `pkg-config`.
- Python 3, for some of the tests.
- `broadwayd` (part of GTK3), for the GTK tests. They run on GTK's
  in-memory Broadway backend, so no window opens on your desktop. Without
  it those tests are skipped.
- `Xvnc` (TigerVNC), for the OpenGL display's test, which runs on a
  headless X server with Mesa's OpenGL. Without it that test is skipped.
- Ghostscript (`gs`), for MoGLi's Project > Plot > PDF; only when it is
  used. It is also used by its test, which skips that part without it.

Fedora:

    sudo dnf install gcc cmake gtk3-devel pkgconf-pkg-config python3 ghostscript tigervnc-server-minimal

Debian and Ubuntu:

    sudo apt install gcc cmake libgtk-3-dev libepoxy-dev pkg-config python3 libgtk-3-bin ghostscript tigervnc-standalone-server

(`libgtk-3-bin` provides `broadwayd`.)

## Building

From the top-level directory of the checkout:

    cmake -S src -B src/build -DCMAKE_BUILD_TYPE=Release
    cmake --build src/build -j

The programs are written to the top-level `bin/` directory:

| Program | What it is |
|---|---|
| `bin/mogli` | MoGLi, the molecular graphics program |
| `bin/convert` | PDB or CSSR file to MoG file |
| `bin/unconvert` | MoG file to PDB or CSSR file |
| `bin/cpk` | CPK, the space-filling renderer |

Everything else the build makes stays in `src/build`. It is ignored by
git, and deleting it removes the build:

    rm -rf src/build

## Testing

    ctest --test-dir src/build

All 9 tests should pass. They open no windows on your desktop.

## Running

Run the programs from `bin/`, for example:

    bin/mogli
    bin/convert -q -p structure.pdb      # writes structure.mog, no window

`README.linux` describes the programs, their options and the environment
variables they read.

MoGLi and CPK read their setup files, `mog.def` and `cpk.def`, from the
current directory, or else from `~/.config/amiga/S/`. To keep MoGLi's files
in one directory of your choice instead, set `MOG_DATA`:

    export MOG_DATA=~/mog-data

`MOG_DATA` is then checked after the current directory and before the
`~/.config` directories, and MoGLi saves its preferences there.

## Desktop launcher

To add MoGLi to your desktop's application menu, with its icon, for your
user only (no root needed):

    src/icons/install.sh              # add --desktop for a desktop icon too
    src/icons/install.sh --uninstall

The launcher runs this checkout's `bin/mogli`, so build first, and keep the
checkout where it is.

## Where things are

| Directory | Contents |
|---|---|
| `src/` | The sources: the 1991-94 programs `mogli` (MoG's sources, and MoGLi's Linux additions beside them), `Convert`, `Unconvert` and `cpk`, with `routines` (their support library) and `bioplib` (BiopLib, for PDB and CSSR files); the Linux code: `gtk` (the GTK interface), `shim` (the AmigaOS compatibility layer), `mogconvert` (the conversions MoGLi, Convert and UnConvert share), `moglib`, `rt`, `icons`, the build (`CMakeLists.txt`, `cmake`), `tests` and `tools` |
| `data/` | Sample molecules: `FragLib` (the fragment library, used by the tests) and `Examples` |
| `amiga/` | The original Amiga programs, distribution and sources, kept as an archive; nothing in it is built |
| `bin/` | The built programs |
