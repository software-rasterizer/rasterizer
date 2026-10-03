#pragma once

#include "types.h"

bool load_tex(const char* path, Texture* out);
void free_texture(const Texture* in);
uint32_t tex_sample(const Texture* tex, double u, double v);
