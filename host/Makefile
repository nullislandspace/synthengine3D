# SynthEngine3D host harness (see ../docs/testing.md).
#
#   make check     build and run the harness self-test
#   make raster    the real rasteriser: one core against two, random scenes
#   make raster-tsan   the same under ThreadSanitizer (clang), fewer scenes
#   make clean
#
# A game's own checker uses the same three include paths and links
# se_host_stub.c the same way; shims/ MUST come before ../include so the
# host umbrella header wins over the badge one.

CC      ?= cc
CFLAGS  ?= -O2 -Wall -Wextra
INCS    := -Ishims -I. -I../include
BUILD   ?= build

.PHONY: check raster raster-tsan clean
check: $(BUILD)/se_host_selftest
	$(BUILD)/se_host_selftest

$(BUILD)/se_host_selftest: se_host_selftest.c se_host_stub.c se_host.h shims/*.h
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(INCS) se_host_selftest.c se_host_stub.c -lm -o $@

# The rasteriser itself (raster/): src/se_scene.c over small shims.
RASTER := -Wno-unused-variable -DSE_SCENE_DEPTH16_INTERNAL=1 -Iraster/shims -Ishims -I../include -I../src/internal \
          raster/se_raster_test.c -lm -lpthread
raster: raster/se_raster_test.c ../src/se_scene.c
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(RASTER) -o $(BUILD)/se_raster_test
	$(BUILD)/se_raster_test
raster-tsan: raster/se_raster_test.c ../src/se_scene.c
	mkdir -p $(BUILD)
	clang -O1 -g -fsanitize=thread $(RASTER) -o $(BUILD)/se_raster_tsan
	$(BUILD)/se_raster_tsan 40

clean:
	rm -rf $(BUILD)
