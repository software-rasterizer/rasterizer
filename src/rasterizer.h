#pragma once  // include header file only once

#include "types.h"

// bounding box
BoundingBox calculate_bounding_box(ObjMesh* mesh);
BoundingBox get_max_bounding_max(ObjMesh* mesh1, const BoundingBox bbox2);

// rendering
void render_triangle(Pixel a, Pixel b, Pixel c, Display* display);
void render(const ObjMesh* mesh, Transform transform, Display* display, BoundingBox bbox);
