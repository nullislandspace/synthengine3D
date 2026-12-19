#pragma once
#include <stdbool.h>
static inline bool esp_ptr_internal(void const* p) { return p != 0; }
