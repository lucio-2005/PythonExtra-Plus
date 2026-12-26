# Draws the Mandelbrot set with a native module, mandel.mpy.
# Run `make` in this folder to build it from mandel.c.
import gint
import mandel

W, H = 198, 112
pixels = bytearray(W * H * 2)
mandel.render(pixels, W, H, 40)

gint.dclear(gint.C_WHITE)
gint.dimage((gint.DWIDTH - W) // 2, (gint.DHEIGHT - H) // 2,
    gint.image_rgb565(W, H, pixels))
gint.dupdate()
gint.getkey()
