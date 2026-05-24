#pragma once  // include header file only once

#include <stdint.h>

#define RASTERIZER_WIDTH 1024
#define RASTERIZER_HEIGHT 512


typedef struct {
    uint32_t display[RASTERIZER_HEIGHT][RASTERIZER_WIDTH];  // colors will be stored as hex, i.e. 0xFFFFFFFF; the last FF is opacity (FF = 100% visible, 00 = transparent)
} Display;


Display* getDisplay();
