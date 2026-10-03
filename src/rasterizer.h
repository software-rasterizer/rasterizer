#pragma once  // include header file only once

#include "types.h"

// bounding box
BoundingBox calculate_bounding_box(ObjMesh* mesh);
BoundingBox get_max_bounding_max(ObjMesh* mesh1, const BoundingBox bbox2);

// rendering
void render_triangle(RasterizerVertex a, RasterizerVertex b, RasterizerVertex c, Texture* tex, Display* display, ZBuffer* zbuffer);
void render(Model* model, Transform transform, Display* display, ZBuffer* zbuffer, BoundingBox bbox);
