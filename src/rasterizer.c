#include <stdio.h>

#include "display.h"
#include "gmath.h"
#include "math.h"
#include "rasterizer.h"



void render_triangle(Point2D a, Point2D b, Point2D c, Display* display) {
    // calculate bounding box
    const uint16_t minX = threeMin(a.x, b.x, c.x);
    const uint16_t minY = threeMin(a.y, b.y, c.y);
    const uint16_t maxX = threeMax(a.x, b.x, c.x);
    const uint16_t maxY = threeMax(a.y, b.y, c.y);

    // calculate area; division by 2 unnecessary
    int64_t area = cross_product(a, b, c);
    if (area < 0) { // change to CCW
        Point2D temp = b;
        b = c;
        c = temp;
        area = -area;
    }
    if (area == 0) return;  // invalid/empty triangle

    for (uint16_t y = minY; y <= maxY; y++) {
        for (uint16_t x = minX; x <= maxX; x++) {
            Point2D p = { x, y };

            int64_t w0 = cross_product(b, c, p);
            int64_t w1 = cross_product(c, a, p);
            int64_t w2 = cross_product(a, b, p);

            if (w0 >= 0 && w1 >= 0 && w2 >= 0) {
                // barycentric coordinates
                double u;
                double v;
                double w;
                barycentric((Point2D){x, y}, a, b, c, &u, &v, &w);

                put_pixel((Pixel){ x, y, 255, 255, 0, 255 }, display);
            }
        }
    }
}
