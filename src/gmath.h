#pragma once

#include <stdint.h>
#include "types.h"

// 2D dot
int64_t cross_product(Point2D a, Point2D b, Point2D c);
void barycentric(Point2D p, Point2D a, Point2D b, Point2D c, double* u, double* v, double* w);
