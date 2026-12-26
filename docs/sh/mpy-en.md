# Compiled modules (`.mpy` files)

On the fx-CG 50 and compatible models, PythonExtra can import compiled modules. There are two types:

- **Bytecode modules** are Python files compiled in advance on a computer. They run at the same speed as the original but load faster and use less memory during import, since the calculator doesn't have to compile them.
- **Native modules** are written in C and compiled to machine code for the calculator's SH4 processor. They're much faster for heavy computations.

Copy the `.mpy` file to the calculator and `import` it like any other module. It can also be run from the file browser. If both `name.py` and `name.mpy` exist in the same folder, **`name.py` is used**.

## Bytecode modules

Build `mpy-cross` from this repository, then use it to compile the module.

```bash
% make -C mpy-cross
% mpy-cross/build/mpy-cross module.py    # creates module.mpy
```

Any `mpy-cross` generating version 6 files works. Don't use `-march`, and avoid `@micropython.native` and `@micropython.viper`; they're not supported for SH4.

## Native modules

You need the [fxSDK](https://git.planet-casio.com/Lephenixnoir/fxsdk) with its compiler, and two Python packages:

```bash
% pip install pyelftools ar
```

A complete example is in [`ports/sh/examples/cg_native`](../../ports/sh/examples/cg_native). Run `make` in that folder, then copy `mandel.mpy` and `cg_native.py` to the calculator. For your own module, copy the folder and change `MOD`, `SRC` and `MPY_DIR` in the `Makefile`. The architecture is `ARCH = sh4eb`.

The API is the same as in [MicroPython's native modules](https://docs.micropython.org/en/latest/develop/natmod.html), with these differences and limits:

- Uninitialized `static` variables work. Initialized variables that aren't `const` don't; set their value in `mpy_init()`.
- Integer divisions and floating-point operations are linked in from `libgcc` automatically. The processor has no FPU, so floats are slow; prefer integers or fixed-point.
- `mp_obj_get_int()` returns an _unsigned_ value in native modules. Store it in an `int` before dividing, comparing or shifting it.
- Modules only have access to MicroPython's API. They cannot call functions from gint or the C library, except for the math library. To draw, fill a buffer and display it from Python with `gint.image()` and `gint.dimage()`.
- Machine code isn't checked in any way. A bug in a native module can crash the calculator, so back up your files.

## Errors

- `incompatible .mpy file`: the file is damaged, or compiled for another version of MicroPython.
- `incompatible .mpy arch`: this is a native module for another processor. Rebuild it with `ARCH=sh4eb`.
