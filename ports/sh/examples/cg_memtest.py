# Check the enlarged Python heap: fill most of it with known data, then verify
# it. It should end with OK.
import gc

def pattern(i):
    return bytes([(i * 37 + k * 11) & 255 for k in range(256)]) * 256

gc.collect()
print("Free:", gc.mem_free() // 1024, "kB")

blocks = []
try:
    while len(blocks) < 48:
        blocks.append(pattern(len(blocks)))
except MemoryError:
    pass
if len(blocks) > 4:
    blocks.pop()    # Leave room to check
print("Filled", len(blocks) * 64, "kB")

bad = 0
for i, b in enumerate(blocks):
    if b != pattern(i):
        bad += 1
print("OK" if bad == 0 else "BAD blocks: %d" % bad)
