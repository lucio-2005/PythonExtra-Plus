# Instructions for AI tools

PythonExtra+ is a version of PythonExtra (MicroPython for CASIO calculators) with more features for the fx-CG 50. The code is mostly in `ports/sh`, shared by three calculators, and `ports/fxcg50`. Most of the rest is from MicroPython.

## Where to read

| To | Read |
|-|-|
| Write a Python program | `docs/sh/modgint-en.md` (drawing, keys, images), `docs/sh/modcasioplot-en.md`, `docs/sh/NWcompat_modules_en.md` |
| Write a module in C | `docs/sh/mpy-en.md`, then `ports/sh/native_api.h` for the functions. Start from the [template](https://github.com/lucio-2005/PythonExtra-Plus-Module) |
| See working examples | `ports/sh/examples` |
| Build or install | `README.md` |
| Know what works, and how fast | `README-PythonExtra.md` |
| Send a change | `CONTRIBUTING.md` |

`docs/` outside of `docs/sh` is MicroPython's documentation. It describes modules and boards that the calculators don't have.

## Changing the code

- Build with the fxSDK: `.github/build.sh`, or `make` in `ports/fxcg50`.
- New features are for the fx-CG 50 only. Put them behind `#ifdef FXCG50` or a `MICROPY_` option, so that `ports/fx9860g3` and `ports/fxcp` keep building the same code as the original.
- Keep changes to shared and MicroPython files small, as updates are merged from the original.
- `pe_native_api_t` in `ports/sh/native_api.h` is append-only: compiled modules depend on its layout.
- Make separate commits with clear names. Start the name with the part that changes, such as `ports/sh:`.
- It can only be fully tested on a calculator, so ask the user to try it.
