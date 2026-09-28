#include <stdlib.h>

#include "display.h"
#include "line.h"


void draw_line(Point2D p1, Point2D p2, Display* display, ZBuffer* zbuffer) {
    const int16_t dx = abs(p2.x - p1.x); // delta x, positive
    const int8_t sx = p1.x < p2.x ? 1 : -1; //
    const int16_t dy = -abs(p2.y - p1.y); // delta y, negative
    const int8_t sy = p1.y < p2.y ? 1 : -1;
    int16_t error = dx + dy;

    while (true) {
        if (p1.x < RASTERIZER_WIDTH && p1.x > 0 && p1.y < RASTERIZER_HEIGHT && p1.y > 0) {
            put_pixel((Pixel3D){ p1.x, p1.y, 0, 255, 0, 0, 255 }, display, zbuffer);
        }

        const int32_t e2 = 2 * error;

        if (e2 >= dy) {
            if (p1.x == p2.x) break;
            error += dy;
            p1.x += sx;
        }
        if (e2 <= dx) {
            if (p1.y == p2.y) break;
            error += dx;
            p1.y += sy;
        }
    }
}


void draw_multi_line(Point2D p1, Point2D p2, uint8_t width, Display* display, ZBuffer* zbuffer) {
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

    // top lines
    for (int i = 0; i < tl; i++) {
        const Point2D newP1 = { .x = p1.x + i, .y = p1.y };
        const Point2D newP2 = { .x = p2.x + i, .y = p2.y };
        draw_line(newP1, newP2, display, zbuffer);
    }

    // bottom lines
    for (int i = 0; i < bl; i++) {
        const Point2D newP1 = { .x = p1.x - i, .y = p1.y };
        const Point2D newP2 = { .x = p2.x - i, .y = p2.y };
        draw_line(newP1, newP2, display, zbuffer);
    }
}
