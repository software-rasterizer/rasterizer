#pragma once

#include "types.h"

void free_mesh(ObjMesh* mesh);
void free_model(Model* model);
Model parse_obj_file(char* fp);
