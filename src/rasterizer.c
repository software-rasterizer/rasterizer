#include <stdio.h>

#include "display.h"
#include "gmath.h"
#include "math.h"
#include "rasterizer.h"



void render_triangle(Pixel a, Pixel b, Pixel c, Display* display) {
    // calculate bounding box
    const uint16_t minX = threeMin(a.pos.x, b.pos.x, c.pos.x);
    const uint16_t minY = threeMin(a.pos.y, b.pos.y, c.pos.y);
    const uint16_t maxX = threeMax(a.pos.x, b.pos.x, c.pos.x);
    const uint16_t maxY = threeMax(a.pos.y, b.pos.y, c.pos.y);

    // calculate area; division by 2 unnecessary
    int64_t area = cross_product(a.pos, b.pos, c.pos);
    if (area < 0) { // change to CCW
        const Point2D temp = b.pos;
        b.pos = c.pos;
        c.pos = temp;
        area = -area;
    }
    if (area == 0) return;  // invalid/empty triangle

    for (uint16_t y = minY; y <= maxY; y++) {
        for (uint16_t x = minX; x <= maxX; x++) {
            Point2D p = { x, y };

            int64_t w0 = cross_product(b.pos, c.pos, p);
            int64_t w1 = cross_product(c.pos, a.pos, p);
            int64_t w2 = cross_product(a.pos, b.pos, p);

            if (w0 >= 0 && w1 >= 0 && w2 >= 0) {
                // barycentric coordinates
                double u;
                double v;
                double w;
                barycentric((Point2D){x, y}, a.pos, b.pos, c.pos, &u, &v, &w);

                put_pixel((Pixel){ x, y, 255, 255, 0, 255 }, display);
            }
        }
    }
}
