#pragma once
// =====================================================================
//  SynthEngine3D  --  INTERNAL  --  scene hooks for other engine files
// ---------------------------------------------------------------------
//  INTERNAL: not reachable from a game's include path and not covered
//  by the versioning contract.
// =====================================================================

#include <stdbool.h>
#include <stdint.h>

// Allocate the textured-triangle list if it does not exist yet. Called
// by se_texture_load() so the list is in place before the first frame
// that needs it, and a game that never loads a texture never pays for it.
// Returns false (logged) if it could not be allocated anywhere.
bool scene_textured_reserve(void);

// `texels` are about to be freed: forget the shaded copies made of them,
// before another texture is loaded at the same address.
void scene_texels_gone(uint16_t const* texels);
