/* Example of a native module that calls gint directly and draws to the VRAM.
   Build it with `make`, then copy vramdemo.mpy and cg_native_vram.py. */

#include "ports/sh/native_api.h"

static pe_native_api_t const *api;

static void draw(int key_count)
{
    /* Gradient, written directly to the VRAM. The pointer has to be loaded
       each time because dupdate() can change it. */
    uint16_t *vram = *api->gint_vram;
    for(int y = 0; y < DHEIGHT; y++)
    for(int x = 0; x < DWIDTH; x++)
        vram[DWIDTH * y + x] = C_RGB(x >> 4, y >> 3, 31 - (x >> 4));

    api->drect(78, 72, DWIDTH - 79, DHEIGHT - 73, C_WHITE);
    api->dtext_opt(DWIDTH / 2, 96, C_BLACK, C_NONE, DTEXT_CENTER, DTEXT_MIDDLE,
        "Drawn by a native module", -1);
    api->dtext_opt(DWIDTH / 2, 128, C_BLACK, C_NONE, DTEXT_CENTER,
        DTEXT_MIDDLE, "EXIT: quit   Others: add a bar", -1);

    /* One bar for each key pressed */
    for(int i = 0; i < key_count; i++)
        api->drect(90 + 12 * i, 140, 98 + 12 * i, 146, C_RED);

    api->dupdate();
}

/* run() -> int: returns the number of keys pressed before EXIT.
   If AC/ON is pressed, getkey() raises KeyboardInterrupt and doesn't return.
   That's fine here because there is nothing to clean up. */
static mp_obj_t run(void)
{
    int key_count = 0;

    api->enter_graphics_mode();
    while(1) {
        draw(key_count % 19);
        if(api->getkey().key == KEY_EXIT)
            break;
        key_count++;
    }
    return mp_obj_new_int(key_count);
}
static MP_DEFINE_CONST_FUN_OBJ_0(run_obj, run);

/* Called when the module is imported */
mp_obj_t mpy_init(mp_obj_fun_bc_t *self, size_t n_args, size_t n_kw,
    mp_obj_t *args)
{
    MP_DYNRUNTIME_INIT_ENTRY
    api = pe_native_api_get();
    mp_store_global(MP_QSTR_run, MP_OBJ_FROM_PTR(&run_obj));
    MP_DYNRUNTIME_INIT_EXIT
}
