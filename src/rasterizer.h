#pragma once  // include header file only once

#include "types.h"

void render_triangle(Pixel a, Pixel b, Pixel c, Display* display);
void render(const ObjMesh* mesh, Transform transform, Display* display);
