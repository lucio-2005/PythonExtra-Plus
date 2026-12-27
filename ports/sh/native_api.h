//---------------------------------------------------------------------------//
//    ____        PythonExtra                                                //
//.-'`_ o `;__,   A community port of MicroPython for CASIO calculators.     //
//.-'` `---`  '   License: MIT (except some files; see LICENSE)              //
//---------------------------------------------------------------------------//
// pe.native_api: Functions that native .mpy modules can call (fx-CG 50 only)
//
// This header is used by both PythonExtra+ and native modules. Modules should
// include it before any gint header, and get the table in mpy_init() with
// pe_native_api_get(). See docs/sh/mpy-en.md.
//---

#ifndef __PYTHONEXTRA_NATIVE_API_H
#define __PYTHONEXTRA_NATIVE_API_H

#if defined(FX9860G) || defined(FXCP)
#error "native_api.h only supports the fx-CG 50"
#endif
/* gint's headers need this, and py/dynruntime.mk doesn't provide it */
#ifndef FXCG50
#define FXCG50
#endif

#include <gint/display.h>
#include <gint/keyboard.h>
#include <sys/types.h>
#include <dirent.h>
#include <fcntl.h>
#include <stdint.h>

#define PE_NATIVE_API_MAGIC    0x50454e41 /* "PENA" */
#define PE_NATIVE_API_VERSION  1

/* THIS STRUCTURE ONLY EVER GROWS AT THE END. Compiled modules have the offsets
   of the fields built in, so never remove, reorder or change the type of a
   field. New fields go at the end and don't change the version, because [size]
   shows whether they're there. Only increase PE_NATIVE_API_VERSION if breaking
   existing modules is unavoidable; they will then refuse to load.

   Fields are identical to the gint or C function of the same name unless
   specified otherwise. */
typedef struct {
    uint32_t magic;
    uint32_t version;
    /* Size of the structure in the running version of PythonExtra+ */
    uint32_t size;

    /*** Screen ***/

    /* Call this before writing to the VRAM directly. It stops the shell from
       drawing over it. dupdate() also does it. */
    void (*enter_graphics_mode)(void);
    /* Address of the VRAM pointer. Read it again after each dupdate(), as the
       VRAM can move: uint16_t *vram = *api->gint_vram; */
    uint16_t *const *gint_vram;
    /* Current window, read-only; change it with dwindow_set() */
    struct dwindow const *dwindow;
    struct dwindow (*dwindow_set)(struct dwindow window);
    void (*dclear)(color_t color);
    /* Same as gint.dupdate() in Python */
    void (*dupdate)(void);
    void (*dpixel)(int x, int y, int color);
    void (*drect)(int x1, int y1, int x2, int y2, int color);
    void (*dline)(int x1, int y1, int x2, int y2, int color);
    void (*dimage)(int x, int y, bopti_image_t const *image);
    void (*dsubimage)(int x, int y, bopti_image_t const *image, int left,
        int top, int width, int height, int flags);
    void (*dtext_opt)(int x, int y, int fg, int bg, int halign, int valign,
        char const *str, int size);
    void (*dsize)(char const *str, font_t const *font, int *w, int *h);

    /*** Keyboard ***/

    /* These two RAISE KeyboardInterrupt if AC/ON is pressed: they don't return
       and the rest of the C function calling them doesn't run. */
    key_event_t (*getkey)(void);
    /* Unlike gint's version the timeout is in milliseconds. If it's negative,
       wait forever. If no key is pressed the event has type KEYEV_NONE. */
    key_event_t (*getkey_opt)(int options, int timeout_ms);
    key_event_t (*pollevent)(void);
    void (*clearevents)(void);
    int (*keydown)(int key);

    /*** Time ***/

    /* 128 Hz counter, wraps around at midnight */
    uint32_t (*rtc_ticks)(void);
    /* RAISES KeyboardInterrupt after the delay if AC/ON was pressed. Use this
       in loops based on pollevent(), so that they can be interrupted. */
    void (*delay_ms)(int ms);

    /*** Files ***/

    /* Unlike the standard version [mode] is mandatory; use 0644. */
    int (*open)(char const *path, int flags, int mode);
    ssize_t (*read)(int fd, void *buf, size_t size);
    ssize_t (*write)(int fd, void const *buf, size_t size);
    off_t (*lseek)(int fd, off_t offset, int whence);
    int (*close)(int fd);
    int (*unlink)(char const *path);
    DIR *(*opendir)(char const *path);
    struct dirent *(*readdir)(DIR *dp);
    int (*closedir)(DIR *dp);

    /* End of the first release of version 1. Add new fields below. */
} pe_native_api_t;

#if MICROPY_ENABLE_DYNRUNTIME

#include "py/dynruntime.h"

/* Get the table, or raise ImportError if the running version of PythonExtra+
   cannot provide everything in this header. Call this in mpy_init(), after
   MP_DYNRUNTIME_INIT_ENTRY. This imports the gint module, which clears the
   VRAM like `import gint` does in Python. */
static inline pe_native_api_t const *pe_native_api_get(void)
{
    /* Do `getattr(__import__("gint"), "_native_api", None)`. We only use qstrs
       that always exist, because mpy_ld.py doesn't look for qstrs in headers;
       this is also why we need getattr() to find __import__(). */
    mp_obj_t getattr = mp_load_global(MP_QSTR_getattr);
    mp_obj_t args[3];
    args[0] = mp_import_name(MP_QSTR_builtins, mp_const_none,
        MP_OBJ_NEW_SMALL_INT(0));
    args[1] = mp_obj_new_str("__import__", 10);
    mp_obj_t import = mp_call_function_n_kw(getattr, 2, 0, args);
    args[0] = mp_obj_new_str("gint", 4);
    args[0] = mp_call_function_n_kw(import, 1, 0, args);
    args[1] = mp_obj_new_str("_native_api", 11);
    args[2] = mp_const_none;
    mp_obj_t obj = mp_call_function_n_kw(getattr, 3, 0, args);

    mp_obj_type_t *ImportError =
        (mp_obj_type_t *)mp_load_global(MP_QSTR_ImportError);
    mp_buffer_info_t buf;
    pe_native_api_t const *api = NULL;

    if(obj != mp_const_none && mp_get_buffer(obj, &buf, MP_BUFFER_READ) &&
       buf.len >= 3 * sizeof(uint32_t))
        api = buf.buf;
    if(api && api->magic == PE_NATIVE_API_MAGIC &&
       api->version != PE_NATIVE_API_VERSION)
        mp_raise_msg(ImportError, MP_ERROR_TEXT(
            "module was built for another native API version"));
    if(!api || api->magic != PE_NATIVE_API_MAGIC ||
       api->size < sizeof(pe_native_api_t))
        mp_raise_msg(ImportError, MP_ERROR_TEXT(
            "PythonExtra+ is too old for this module"));
    return api;
}

#endif /* MICROPY_ENABLE_DYNRUNTIME */

#endif /* __PYTHONEXTRA_NATIVE_API_H */
