# Building and installing MoG on Linux

MoG builds two ways from the same sources:

- **GTK3** (`bin/mog`, `bin/convert`, `bin/unconvert`, `bin/cpk`): the Linux
  desktop versions.
- **SDL2** (`bin/mog.sdl`, `bin/convert.sdl`, `bin/unconvert.sdl`,
  `bin/cpk.sdl`): the original Amiga programs, unchanged, running on an
  AmigaOS compatibility layer.

One CMake build makes both. The build directory is `linux/build`.

## Requirements

- A C compiler (GCC; tested with GCC 13) and CMake 3.18 or later.
- SDL2 development files, including SDL2's test library (`libSDL2_test`).
- GTK3 development files and `pkg-config`. Without GTK3 only the SDL2
  programs are built.
- Python 3, for some of the tests.
- `broadwayd` (part of GTK3), for the GTK tests. They run on GTK's
  in-memory Broadway backend, so no window opens on your desktop. Without
  it those tests are skipped.
- Ghostscript (`gs`), for MoG's Project > Plot > PDF; only when it is
  used. It is also used by its test, which skips that part without it.

Fedora:

    sudo dnf install gcc cmake SDL2-devel gtk3-devel pkgconf-pkg-config python3 ghostscript

Debian and Ubuntu:

    sudo apt install gcc cmake libsdl2-dev libgtk-3-dev pkg-config python3 libgtk-3-bin ghostscript

(`libgtk-3-bin` provides `broadwayd`.)

## Building

From the top-level directory of the checkout:

    cmake -S linux -B linux/build -DCMAKE_BUILD_TYPE=Release
    cmake --build linux/build -j

The programs are written to the top-level `bin/` directory:

| GTK3 | SDL2 (Amiga) | What it is |
|---|---|---|
| `bin/mog` | `bin/mog.sdl` | MoG, the molecular graphics program |
| `bin/convert` | `bin/convert.sdl` | PDB or CSSR file to MoG file |
| `bin/unconvert` | `bin/unconvert.sdl` | MoG file to PDB or CSSR file |
| `bin/cpk` | `bin/cpk.sdl` | CPK, the space-filling renderer |

Two more programs stay in the build directory: `linux/build/makemog`, the
command-line converter SciTech distributed as example source, and
`linux/build/cf`, the PLT: font compiler.

Everything else the build makes stays in `linux/build`. It is ignored by
git, and deleting it removes the build:

    rm -rf linux/build

## Testing

    ctest --test-dir linux/build

All 21 tests should pass. They open no windows on your desktop.

## Running

Run the programs from `bin/`, for example:

    bin/mog
    bin/convert -q -p structure.pdb      # writes structure.mog, no window

`linux/README` describes the programs, their options and the environment
variables they read.

MoG and CPK read their setup files, `mog.def` and `cpk.def`, from the
current directory, or else from `~/.config/amiga/S/`. To keep MoG's files
in one directory of your choice instead, set `MOG_DATA`:

    export MOG_DATA=~/mog-data

`MOG_DATA` is then checked after the current directory and before the
`~/.config` directories, and the GTK MoG saves its preferences there.

## Desktop launcher

To add MoG to your desktop's application menu, with its icon, for your
user only (no root needed):

    linux/icons/install.sh              # add --desktop for a desktop icon too
    linux/icons/install.sh --uninstall

The launcher runs this checkout's `bin/mog`, so build first, and keep the
checkout where it is.

## Where things are

| Directory | Contents |
|---|---|
| `src/` | The original sources that are built: `MoG`, `Convert`, `Unconvert`, `cpk`, `routines` (the support library), `bioplib` (BiopLib, used for PDB and CSSR files by the GTK versions) and `ff185` (the IFF headers) |
| `linux/` | The Linux port: the AmigaOS compatibility layer, the GTK and SDL2 code, the build (`CMakeLists.txt`) and the tests |
| `amiga/` | The Amiga programs and distribution, and the code that is not built; the tests use some of its data (`amiga/Distribution/FragLib`, `amiga/PLT`) |
| `bin/` | The built programs |
