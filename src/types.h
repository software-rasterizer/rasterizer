#pragma once

#include <stdint.h>

#define RASTERIZER_WIDTH 1024
#define RASTERIZER_HEIGHT 512

typedef struct {
    uint32_t display[RASTERIZER_HEIGHT][RASTERIZER_WIDTH];  // colors will be stored as hex, i.e. 0xFFFFFFFF; the last FF is opacity (FF = 100% visible, 00 = transparent)
} Display;

typedef struct {
    uint16_t x;
    uint16_t y;
} Point2D;

typedef struct {
    uint8_t r;
    uint8_t g;
    uint8_t b;
    uint8_t a;
} RGBAColor;

typedef struct {
    Point2D pos;
    RGBAColor color;
} Pixel;
