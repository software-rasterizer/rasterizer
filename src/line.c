#include <stdlib.h>

#include "display.h"


void draw_line(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, Display* display) {
    int16_t dx = abs(x1 - x0);  // delta x, positive
    int8_t sx = x0 < x1 ? 1 : -1;  //
    int16_t dy = -abs(y1 - y0);  // delta y, negative
    int8_t sy = y0 < y1 ? 1 : -1;
    int16_t error = dx + dy;

    while (true) {
        if (x0 < RASTERIZER_WIDTH && x0 > 0 && y0 < RASTERIZER_HEIGHT && y0 > 0) {
            put_pixel(x0, y0, 255, 0, 0, 255, display);
        }

        int32_t e2 = 2 * error;

        if (e2 >= dy) {
            if (x0 == x1) break;
            error += dy;
            x0 += sx;
        }
        if (e2 <= dx) {
            if (y0 == y1) break;
            error += dx;
            y0 += sy;
        }
    }
}

void draw_multi_line(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, Display* display, uint8_t width) {
    // draw half on top and half on bottom
    if (width - 1 <= 0) {
        return;
    }

    uint8_t tl = 0;
    uint8_t bl = 0;

    if (width % 2 == 0) {
        tl = bl = width / 2;
    } else {
        tl = (width + 1) / 2;
        bl = (width - 1) / 2;
    }

    for (int i = 0; i < tl; i++) {
        draw_line(x0 + i, y0, x1 + i, y1, display);
    }
    for (int i = 0; i < bl; i++) {
        draw_line(x0 - i, y0, x1 - i, y1, display);
    }
}