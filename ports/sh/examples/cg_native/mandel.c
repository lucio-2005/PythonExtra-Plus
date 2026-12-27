/* Example of a native module for PythonExtra+: renders the Mandelbrot set.
   Build it with `make`, then copy mandel.mpy and cg_native.py to the calc. */

#include "py/dynruntime.h"

/* Numbers are in 4.28 fixed-point, as the SH4 in the calculator has no FPU */
static inline int32_t fmul(int32_t a, int32_t b)
{
    return ((int64_t)a * b) >> 28;
}

static int iterate(int32_t cx, int32_t cy, int max_iter)
{
    int32_t x = 0, y = 0;
    for(int i = 0; i < max_iter; i++) {
        int32_t x2 = fmul(x, x);
        int32_t y2 = fmul(y, y);
        if((uint32_t)x2 + (uint32_t)y2 > (4u << 28))
            return i;
        y = 2 * fmul(x, y) + cy;
        x = x2 - y2 + cx;
    }
    return max_iter;
}

/* render(buffer, width, height, max_iter)
   Fills a buffer of width*height pixels in RGB565 format */
static mp_obj_t render(size_t n_args, mp_obj_t const *args)
{
    mp_buffer_info_t buf;
    mp_get_buffer_raise(args[0], &buf, MP_BUFFER_WRITE);
    int width = mp_obj_get_int(args[1]);
    int height = mp_obj_get_int(args[2]);
    int max_iter = mp_obj_get_int(args[3]);

    if(width <= 0 || height <= 0 || width > 1024 || height > 1024 ||
       buf.len < (size_t)(width * height * 2))
        mp_raise_ValueError(MP_ERROR_TEXT("buffer too small or invalid size"));

    uint8_t *px = buf.buf;
    int32_t step = (3 << 28) / width;

    for(int y = 0; y < height; y++)
    for(int x = 0; x < width; x++) {
        int32_t cx = x * step - (9 << 26);
        int32_t cy = (y - height / 2) * step;
        int i = iterate(cx, cy, max_iter);
        int color = (i >= max_iter) ? 0 : ((i & 31) << 11) | ((i & 15) << 7) | 15;
        *px++ = color >> 8;
        *px++ = color;
    }
    return mp_const_none;
}
static MP_DEFINE_CONST_FUN_OBJ_VAR_BETWEEN(render_obj, 4, 4, render);

/* Called when the module is imported */
mp_obj_t mpy_init(mp_obj_fun_bc_t *self, size_t n_args, size_t n_kw,
    mp_obj_t *args)
{
    MP_DYNRUNTIME_INIT_ENTRY
    mp_store_global(MP_QSTR_render, MP_OBJ_FROM_PTR(&render_obj));
    MP_DYNRUNTIME_INIT_EXIT
}
