#pragma once  // include header file only once

#include "types.h"

// bounding box
BoundingBox calculate_bounding_box(ObjMesh* mesh);
BoundingBox get_max_bounding_max(ObjMesh* mesh1, const BoundingBox bbox2);

// rendering
void render_triangle(Pixel3D a, Pixel3D b, Pixel3D c, Display* display, ZBuffer* zbuffer);
void render(const ObjMesh* mesh, Transform transform, Display* display, ZBuffer* zbuffer, BoundingBox bbox);
