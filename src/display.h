#pragma once

#include <stdint.h>
#include "rasterizer.h"

typedef struct {
    uint32_t display[RASTERIZER_HEIGHT][RASTERIZER_WIDTH];  // colors will be stored as hex, i.e. 0xFFFFFFFF; the last FF is opacity (FF = 100% visible, 00 = transparent)
} Display;


Display* getDisplay();

void put_pixel(uint16_t x, uint16_t y, uint8_t r, uint8_t g, uint8_t b, uint8_t a, Display* display);
