#pragma once

#include "types.h"

void free_mesh(ObjMesh* mesh);
ObjMesh parse_obj_file(char* fp);