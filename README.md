# <img src="ports/fxcg50/icon-uns.png" alt="" width="92" align="right"> PythonExtra+

Python for the CASIO fx-CG 50, with more memory, faster maths and modules written in C.

PythonExtra+ is an unofficial version of [PythonExtra](https://git.planet-casio.com/Lephenixnoir/PythonExtra), Lephenixnoir's port of [MicroPython](https://micropython.org) to CASIO calculators. It has everything from the original's development version, plus the features below.

| | |
|:-:|:-:|
| ![Mandelbrot set drawn on a white screen](docs/sh/images/cg_native.png) | ![Colour gradient with a white text box and five red bars](docs/sh/images/cg_native_vram.png) |
| [`cg_native`](ports/sh/examples/cg_native): computed in C, displayed from Python | [`cg_native_vram`](ports/sh/examples/cg_native_vram): drawn entirely from C |

## What it adds

| Feature | PythonExtra | PythonExtra+ |
|-|-|-|
| Free memory for Python | About 460 kB | About 3.3 MB |
| Compiled modules (`.mpy`) | No | Yes, they import without being compiled on the calculator |
| Modules written in C | No | Yes, and they can [draw, read keys and use files](docs/sh/mpy-en.md#calling-gint-from-a-native-module) |
| Decimal numbers | Standard GCC routines | Faster routines, with the same results |
| Importing files | Read 20 bytes at a time | Read 4 kB at a time |

These are for the **fx-CG 50**, also sold as the Graph 90+E. The fx-9860G III and fx-CP 400 versions are the same as in the original.

## Installing

1. Back up your calculator. A mistake in a C module can crash it.
2. Download `PythonExtraPlus.g3a` from the [latest release](../../releases/latest). You can also [build it](#building).
3. Connect the calculator by USB, copy the file to its main storage and eject it.

It can be installed next to the original PythonExtra. To try the new features, also copy the files in `examples.zip` and open `cg_native.py`.

## Writing programs

Your Python programs for PythonExtra work as they are. The available modules are:

- [`gint`](docs/sh/modgint-en.md): fast drawing, images, fonts and keyboard input
- [`casioplot`](docs/sh/modcasioplot-en.md): compatible with CASIO's own Python app
- [NumWorks modules](docs/sh/NWcompat_modules_en.md): run programs made for NumWorks calculators
- [Compiled and C modules](docs/sh/mpy-en.md): how to make them, with examples. To start your own, use the [module template](https://github.com/lucio-2005/PythonExtra-Plus-Module)

There are more programs to try in [`ports/sh/examples`](ports/sh/examples).

## Building

With Docker, there's nothing else to install:

```bash
docker run --rm --user "$(id -u):$(id -g)" -e HOME=/tmp -v "$PWD:/src" \
    ghcr.io/lucio-2005/fxsdk-cg50:0.0.0 .github/build.sh
```

The add-in and the examples are then in the `out` folder. This is also what [GitHub Actions](.github/workflows/build.yml) does after each change.

To get exactly the same add-in as in a release after 1.0.0, check out its tag, use the image named `PINNED` in that workflow, and add the version at the end of the command, such as `.github/build.sh v1.0.1`.

If you already have the [fxSDK](https://git.planet-casio.com/Lephenixnoir/fxsdk), with [gint](https://git.planet-casio.com/Lephenixnoir/gint) and [JustUI](https://git.planet-casio.com/Lephenixnoir/JustUI), run `make` in `ports/fxcg50`.

## Status

This is a personal project and some of it is new. It has been tested on a real fx-CG 50. The faster maths have also been compared with a PC's results in 300 million cases, with no differences. If something doesn't work, please open an issue here rather than contacting the author of the original.

## Credits and licence

- [Lephenixnoir](https://git.planet-casio.com/Lephenixnoir) made PythonExtra, the fxSDK, gint and JustUI, with contributions from the [Planète Casio](https://www.planet-casio.com) community.
- [MicroPython](https://micropython.org) is by Damien George and its contributors.

PythonExtra+ is under the [MIT licence](LICENSE), except for some files listed there.

The original READMEs are [here for PythonExtra](README-PythonExtra.md), with benchmarks and compatibility lists, and [here for MicroPython](README-MicroPython.md).
