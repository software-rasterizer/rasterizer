#pragma once

#include "types.h"

void draw_line(Point2D p1, Point2D p2, Display* display, ZBuffer* zbuffer);

void draw_multi_line(Point2D p1, Point2D p2, uint8_t width, Display* display, ZBuffer* zbuffer);
