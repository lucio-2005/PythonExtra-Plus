include ../../py/mkenv.mk

SH_CFLAGS := -DFXCG50
TARGETCASIO := "FXCG50"
SH_LDFLAGS := -T fxcg50.ld -ljustui-cg -lm -lgint-cg -lc -lgint-cg -lgcc

SH_ASSETS := img_modifier_states.png font_9.png font_13.png font_19.png PoliceNW
SH_METADATA := fxconv-metadata.txt
SH_CONVFLAGS := --cg

all: PythonExtraPlus.g3a

ICONS_RELEASE := --icon-uns=icon-uns.png --icon-sel=icon-sel.png
ICONS_DEV := --icon-uns=icon-uns-dev.png --icon-sel=icon-sel-dev.png

# Use the date of the last commit, so that building the same version twice gives
# the same file
DATE := $(shell TZ=UTC git log -1 --format=%cd --date=format-local:%Y.%m%d.%H%M)

# The internal name must be different from PythonExtra's to install both
PythonExtraPlus.g3a: $(BUILD)/firmware.bin
	fxgxa --g3a -n PythonExtra+ --internal=@PYEXTRAP --date=$(DATE) $(ICONS_$(BUILDTYPE)) $< -o $@

send: all
	fxlink -sw PythonExtraPlus.g3a

include $(TOP)/ports/sh/Makefile
