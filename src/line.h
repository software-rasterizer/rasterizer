#pragma once

#include <stdint.h>


void draw_line(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, Display* display);
void draw_multi_line(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, Display* display, uint8_t width);
