# Draws to the VRAM from a native module, vramdemo.mpy.
# Run `make` in this folder to build it from vramdemo.c.
import vramdemo

print("Keys pressed:", vramdemo.run())
