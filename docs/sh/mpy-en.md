# Compiled modules (`.mpy` files)

On the fx-CG 50 and compatible models, PythonExtra+ can import compiled modules. There are two types:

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

The easiest way to start is the [module template](https://github.com/lucio-2005/PythonExtra-Plus-Module), which builds with Docker or on GitHub. The rest of this section explains how to do it from this repository.

You need the [fxSDK](https://git.planet-casio.com/Lephenixnoir/fxsdk) with its compiler, and two Python packages:

```bash
% pip install pyelftools ar
```

A complete example is in [`ports/sh/examples/cg_native`](../../ports/sh/examples/cg_native). Run `make` in that folder, then copy `mandel.mpy` and `cg_native.py` to the calculator. For your own module, copy the folder and change `MOD`, `SRC` and `MPY_DIR` in the `Makefile`. The architecture is `ARCH = sh4eb`.

The API is the same as in [MicroPython's native modules](https://docs.micropython.org/en/latest/develop/natmod.html), with these differences and limits:

- Uninitialized `static` variables work. Initialized variables that aren't `const` don't; set their value in `mpy_init()`.
- Integer divisions and floating-point operations are linked in from `libgcc` automatically. The processor has no FPU, so floats are slow; prefer integers or fixed-point.
- `mp_obj_get_int()` returns an _unsigned_ value in native modules. Store it in an `int` before dividing, comparing or shifting it.
- Modules can call gint through a [table of functions](#calling-gint-from-a-native-module). Other gint or C library functions aren't available, except for the math library.
- The compiler may generate calls to `memcpy()` and `memset()`, for instance to initialize structures. If you get `undefined symbol: memcpy`, define them in your module:
  ```c
  void *memcpy(void *d, const void *s, size_t n) { return mp_fun_table.memmove_(d, s, n); }
  void *memset(void *d, int c, size_t n) { return mp_fun_table.memset_(d, c, n); }
  ```
- Machine code isn't checked in any way. A bug in a native module can crash the calculator, so back up your files.

## Calling gint from a native module

Include [`ports/sh/native_api.h`](../../ports/sh/native_api.h) before any gint header, and get the table in `mpy_init()`:

```c
#include "ports/sh/native_api.h"

static pe_native_api_t const *api;

mp_obj_t mpy_init(mp_obj_fun_bc_t *self, size_t n_args, size_t n_kw, mp_obj_t *args)
{
    MP_DYNRUNTIME_INIT_ENTRY
    api = pe_native_api_get();
    /* ... */
    MP_DYNRUNTIME_INIT_EXIT
}
```

Then call functions with `api->drect(...)`. Types and constants such as `key_event_t`, `KEY_EXE` or `C_WHITE` come from gint's headers. Getting the table imports the `gint` module, so it clears the VRAM like `import gint` does in Python.

A complete example is in [`ports/sh/examples/cg_native_vram`](../../ports/sh/examples/cg_native_vram).

| | Fields |
|-|--------|
| Screen | `enter_graphics_mode`, `gint_vram`, `dwindow`, `dwindow_set`, `dclear`, `dupdate`, `dpixel`, `drect`, `dline`, `dimage`, `dsubimage`, `dtext_opt`, `dsize` |
| Keyboard | `getkey`, `getkey_opt`, `pollevent`, `clearevents`, `keydown` |
| Time | `rtc_ticks`, `delay_ms` |
| Files | `open`, `read`, `write`, `lseek`, `close`, `unlink`, `opendir`, `readdir`, `closedir` |

They work like the gint or C function of the same name, except for these points:

- **`gint_vram`** is the address of gint's VRAM pointer. Get the VRAM with `uint16_t *vram = *api->gint_vram;` and do it again after each `dupdate()`, because it can change. The pixel at (x, y) is `vram[DWIDTH * y + x]`. Nothing checks that you stay within the screen.
- **`enter_graphics_mode()`** must be called before writing to the VRAM directly. Otherwise, the shell may draw over it. Printing text brings the shell back.
- **`dwindow`** is a pointer to the current window. Restore the window before returning to Python or waiting for a key, as the shell is also limited by it.
- **`getkey_opt(options, timeout_ms)`** takes a timeout in milliseconds, or a negative number to wait forever. The event has type `KEYEV_NONE` if no key was pressed.
- **`open(path, flags, mode)`** always needs a mode, which can be 0644. Functions return -1 or `NULL` on error, but `errno` isn't available.

### AC/ON and `KeyboardInterrupt`

When the user presses AC/ON, `getkey()`, `getkey_opt()` and `delay_ms()` raise `KeyboardInterrupt`. **They don't return**: execution leaves your C functions immediately and goes back to Python. Before calling them, close files, restore the window, and leave your data in a valid state. Memory allocated with `m_malloc()` is garbage collected as usual.

The other functions never raise exceptions. A loop which only uses `pollevent()` or `keydown()` cannot be interrupted, so add a call to `delay_ms()` in it.

### Versions

The table starts with a magic number, a version, and its size. New functions are only added at the end and don't change the version, so a compiled module keeps working with later versions of PythonExtra+. The version only changes if existing modules would break. `pe_native_api_get()` checks all this and raises `ImportError` if:

- PythonExtra+ is older than the `native_api.h` used to build the module, even if the module doesn't use the new functions. Update PythonExtra+, or build with the older header.
- The version is different. Rebuild the module.

## Errors

- `incompatible .mpy file`: the file is damaged, or compiled for another version of MicroPython.
- `incompatible .mpy arch`: this is a native module for another processor. Rebuild it with `ARCH=sh4eb`.
- `PythonExtra+ is too old for this module` or `module was built for another native API version`: see [Versions](#versions).
