//---------------------------------------------------------------------------//
//    ____        PythonExtra                                                //
//.-'`_ o `;__,   A community port of MicroPython for CASIO calculators.     //
//.-'` `---`  '   License: MIT (except some files; see LICENSE)              //
//---------------------------------------------------------------------------//

#include "py/mphal.h"
#include "console.h"
#include <gint/display.h>
#include <gint/keyboard.h>
#include <unistd.h>

int mp_hal_stdin_rx_chr(void)
{
    while(1) {
        key_event_t ev = getkey();
        int code_point = console_key_event_to_char(ev);
        if(code_point != 0)
            return code_point;
    }
}

mp_uint_t mp_hal_stdout_tx_strn(const char *str, mp_uint_t len)
{
    int r = write(STDOUT_FILENO, str, len);
    return (r < 0 ? 0 : r);
}

#ifdef MICROPY_SYNC_CODE_CACHES
/* Make native code that was just loaded in RAM ready for execution. The SH4 has
   separate operand and instruction caches with no coherency between them, so we
   write back the former and then invalidate the latter, by 32-byte lines. */
void pe_sync_code_caches(void const *start, unsigned int size)
{
    uint32_t const line = 32;
    uint32_t first = (uint32_t)start & -line;
    uint32_t end = (uint32_t)start + size;

    for(uint32_t a = first; a < end; a += line)
        __asm__ volatile("ocbwb @%0" :: "r"(a) : "memory");
    __asm__ volatile("synco" ::: "memory");
    /* icbi also discards the instructions that have already been fetched */
    for(uint32_t a = first; a < end; a += line)
        __asm__ volatile("icbi @%0" :: "z"(a) : "memory");
}
#endif
