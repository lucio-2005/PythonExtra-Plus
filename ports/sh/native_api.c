//---------------------------------------------------------------------------//
//    ____        PythonExtra                                                //
//.-'`_ o `;__,   A community port of MicroPython for CASIO calculators.     //
//.-'` `---`  '   License: MIT (except some files; see LICENSE)              //
//---------------------------------------------------------------------------//
// pe.native_api: Functions that native .mpy modules can call (fx-CG 50 only)

#include "native_api.h"
#include "py/runtime.h"
#include "py/objstr.h"
#include <gint/clock.h>
#include <gint/gint.h>
#include <gint/rtc.h>
#include <stddef.h>
#include <unistd.h>

extern void pe_enter_graphics_mode(void);
extern void pe_dupdate(void);
extern key_event_t pe_native_getkey_opt(int options, int timeout_ms);

static void native_dupdate(void)
{
    pe_enter_graphics_mode();
    pe_dupdate();
}

static key_event_t native_getkey(void)
{
    return pe_native_getkey_opt(GETKEY_DEFAULT, -1);
}

static void native_delay_ms(int ms)
{
    if(ms > 0)
        sleep_us((uint64_t)ms * 1000);
    mp_handle_pending(true);
}

/* Like in fdfile.c, anything that may use BFile needs a world switch. */

static int native_open(char const *path, int flags, int mode)
{
    return gint_world_switch(GINT_CALL(open, path, flags, mode));
}

static ssize_t native_read(int fd, void *buf, size_t size)
{
    return gint_world_switch(GINT_CALL(read, fd, buf, size));
}

static ssize_t native_write(int fd, void const *buf, size_t size)
{
    return gint_world_switch(GINT_CALL(write, fd, buf, size));
}

static off_t native_lseek(int fd, off_t offset, int whence)
{
    return gint_world_switch(GINT_CALL(lseek, fd, offset, whence));
}

static int native_close(int fd)
{
    return gint_world_switch(GINT_CALL(close, fd));
}

static int native_unlink(char const *path)
{
    return gint_world_switch(GINT_CALL(unlink, path));
}

static DIR *native_opendir(char const *path)
{
    return (DIR *)gint_world_switch(GINT_CALL(opendir, path));
}

/* opendir() reads the whole folder, so the other two only access memory. */

static pe_native_api_t const native_api = {
    .magic               = PE_NATIVE_API_MAGIC,
    .version             = PE_NATIVE_API_VERSION,
    .size                = sizeof(pe_native_api_t),

    .enter_graphics_mode = pe_enter_graphics_mode,
    .gint_vram           = &gint_vram,
    .dwindow             = &dwindow,
    .dwindow_set         = dwindow_set,
    .dclear              = dclear,
    .dupdate             = native_dupdate,
    .dpixel              = dpixel,
    .drect               = drect,
    .dline               = dline,
    .dimage              = dimage,
    .dsubimage           = dsubimage,
    .dtext_opt           = dtext_opt,
    .dsize               = dsize,

    .getkey              = native_getkey,
    .getkey_opt          = pe_native_getkey_opt,
    .pollevent           = pollevent,
    .clearevents         = clearevents,
    .keydown             = keydown,

    .rtc_ticks           = rtc_ticks,
    .delay_ms            = native_delay_ms,

    .open                = native_open,
    .read                = native_read,
    .write               = native_write,
    .lseek               = native_lseek,
    .close               = native_close,
    .unlink              = native_unlink,
    .opendir             = native_opendir,
    .readdir             = readdir,
    .closedir            = closedir,
};

/* Compiled modules depend on this; it must never change. */
_Static_assert(offsetof(pe_native_api_t, closedir) == 31 * 4,
    "fields of pe_native_api_t have been moved");

/* gint._native_api: a bytes object whose data is the table itself, so that
   modules can get its address with the buffer protocol. */
const mp_obj_str_t pe_native_api_obj = {
    { &mp_type_bytes }, 0, sizeof native_api, (byte const *)&native_api
};
