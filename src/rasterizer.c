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
    // ensure this is CCW for Pineda's to work
    if (area < 0) {
        const Point2D temp = b.pos;
        b.pos = c.pos;
        c.pos = temp;
        area = -area;
    }
    if (area == 0) return;  // invalid/empty triangle

    for (uint16_t y = minY; y <= maxY; y++) {
        for (uint16_t x = minX; x <= maxX; x++) {
            Point2D p = { x, y };

            // barycentric coordinates
            double u;
            double v;
            double w;
            barycentric((Point2D){x, y}, a.pos, b.pos, c.pos, &u, &v, &w);

            if (u >= 0 && v >= 0 && w >= 0) {
                uint8_t rVal = (uint8_t)(u * a.color.r + v * b.color.r + w * c.color.r);
                uint8_t gVal = (uint8_t)(u * a.color.g + v * b.color.g + w * c.color.g);
                uint8_t bVal = (uint8_t)(u * a.color.b + v * b.color.b + w * c.color.b);

                put_pixel((Pixel){ x, y, rVal, gVal, bVal, 255 }, display);
            }
        }
    }
}
