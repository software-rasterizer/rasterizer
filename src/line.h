#pragma once

#include <stdint.h>
#include "types.h"

void draw_line(Point2D p1, Point2D p2, Display* display);

void draw_multi_line(Point2D p1, Point2D p2, Display* display, uint8_t width);
