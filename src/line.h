#pragma once

#include <stdint.h>

typedef struct {
    int16_t x;
    int16_t y;
} Point2D;

void draw_line(Point2D* p1, Point2D* p2, Display* display);

void draw_multi_line(Point2D* p1, Point2D* p2, Display* display, uint8_t width);
