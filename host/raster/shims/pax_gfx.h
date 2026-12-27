#pragma once
// Host stand-in for pax_gfx.h: a buffer se_scene.c can draw into.
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
typedef struct {
    void* pixels;
    bool  reverse_endianness;
} pax_buf_t;
typedef uint32_t pax_col_t;
static inline void* pax_buf_get_pixels(pax_buf_t* b) { return b->pixels; }
