#pragma once

#include "constants.h"
#include "types.h"


void record_triangles(uint64_t tris, double time);
void record_frame_time(double ft);
BenchmarkResults get_benchmarks();
