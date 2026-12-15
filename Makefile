# Closed Loop build. Run inside the QNX SDP 8.0 environment:
#   make ARCH=x86_64      (QEMU)            with QNX SDP 8.0 sourced, or
#   make ARCH=aarch64le   (Raspberry Pi 5)  through $QNX_WRAPPER . '<cmd>'
# Host-only detector tests (no SDP needed): make host-test
ARCH ?= x86_64
CC_QNX = qcc -Vgcc_nto$(ARCH)
CFLAGS = -O2 -Wall -Wextra -Werror -std=gnu11 -D_QNX_SOURCE
OUT = build/$(ARCH)

COMMON = src/common/scene.c
BINS = camd visiond warnd ivi peek exfil adv shmlab shmdrop clips fakegpio

all: $(addprefix $(OUT)/,$(BINS))

$(OUT):
	mkdir -p $@

# Pi 5 defaults: Screen cluster on (libscreen is in the SDP). The real camera
# needs the Sensor Framework package's libcamapi: make ARCH=aarch64le CAMAPI=1
ifeq ($(ARCH),aarch64le)
SCREEN ?= 1
endif
CAM_SRC = src/camd/camd.c src/camd/cam_sensor.c $(COMMON)
CAM_LIBS = -lsecpol -lm
ifeq ($(CAMAPI),1)
CFLAGS_C = -DHAVE_CAMAPI
CAM_LIBS += -lcamapi
endif
$(OUT)/camd: $(CAM_SRC) src/camd/cam_sensor.h src/common/jail.h src/common/perm.h | $(OUT)
	$(CC_QNX) $(CFLAGS) $(CFLAGS_C) -o $@ $(CAM_SRC) $(CAM_LIBS)

$(OUT)/visiond: src/vision/visiond.c src/vision/detect.c src/common/jail.h | $(OUT)
	$(CC_QNX) $(CFLAGS) -o $@ src/vision/visiond.c src/vision/detect.c -lsecpol -lm

WARN_SRC = src/warn/warnd.c src/warn/out_line.c src/warn/out_gpio.c src/warn/out_screen.c src/warn/cluster_draw.c
WARN_LIBS = -lsecpol -lm
ifeq ($(SCREEN),1)
CFLAGS_W = -DHAVE_SCREEN
WARN_LIBS += -lscreen -lm
endif
$(OUT)/warnd: $(WARN_SRC) src/warn/out.h src/warn/cluster_draw.h | $(OUT)
	$(CC_QNX) $(CFLAGS) $(CFLAGS_W) -o $@ $(WARN_SRC) $(WARN_LIBS)

$(OUT)/ivi: src/ivi/ivi.c | $(OUT)
	$(CC_QNX) $(CFLAGS) -o $@ $^

$(OUT)/peek: src/attack/peek.c | $(OUT)
	$(CC_QNX) $(CFLAGS) -o $@ $^ -lsecpol

$(OUT)/adv: src/attack/adv.c src/common/jail.h | $(OUT)
	$(CC_QNX) $(CFLAGS) -o $@ src/attack/adv.c -lsecpol

$(OUT)/exfil: src/attack/exfil.c src/common/jail.h | $(OUT)
	$(CC_QNX) $(CFLAGS) -o $@ src/attack/exfil.c -lsecpol -lsocket

$(OUT)/shmlab: src/attack/shmlab.c src/common/jail.h | $(OUT)
	$(CC_QNX) $(CFLAGS) -o $@ src/attack/shmlab.c -lsecpol -lcontainer

$(OUT)/shmdrop: src/attack/shmdrop.c | $(OUT)
	$(CC_QNX) $(CFLAGS) -static -o $@ $^

$(OUT)/fakegpio: src/tools/fakegpio.c | $(OUT)
	$(CC_QNX) $(CFLAGS) -o $@ $^

$(OUT)/clips: tests/clips.c src/vision/detect.c $(COMMON) | $(OUT)
	$(CC_QNX) $(CFLAGS) -o $@ $^ -lm

host-test:
	mkdir -p build/host
	cc -O2 -Wall -Wextra -o build/host/clips tests/clips.c src/vision/detect.c $(COMMON) -lm
	./build/host/clips 25
	cc -O2 -Wall -Wextra -o build/host/render_cluster tests/render_cluster.c src/warn/cluster_draw.c -lz -lm
	./build/host/render_cluster ui/screenshots

clean:
	rm -rf build

.PHONY: all clean host-test
