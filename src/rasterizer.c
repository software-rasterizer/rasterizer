#include <stdio.h>

#include "display.h"
#include "math.h"
#include "rasterizer.h"


// calculates whether c is on right or left of a <-> b
// left -> c > 0; right -> c < 0; on line -> c = 0
// the result of this is 2 * area
int64_t dot_product(const Point2D a, const Point2D b, const Point2D c) {
    int32_t bax = b.x - a.x;
    int32_t bay = b.y - a.y;
    int32_t cax = c.x - a.x;
    int32_t cay = c.y - a.y;

    return bax * cay - bay * cax;
}

void render_triangle(Point2D p1, Point2D p2, Point2D p3, Display* display) {
    // calculate bounding box
    const uint16_t minX = threeMin(p1.x, p2.x, p3.x);
    const uint16_t minY = threeMin(p1.y, p2.y, p3.y);
    const uint16_t maxX = threeMax(p1.x, p2.x, p3.x);
    const uint16_t maxY = threeMax(p1.y, p2.y, p3.y);

    // calculate area; division by 2 unnecessary
    int64_t area = dot_product(p1, p2, p3);
    if (area < 0) { // change to CCW
        Point2D temp = p2;
        p2 = p3;
        p3 = temp;
        area = -area;
    }
    if (area == 0) return;  // invalid/empty triangle

    for (uint16_t y = minY; y <= maxY; y++) {
        for (uint16_t x = minX; x <= maxX; x++) {
            Point2D p = { x, y };

            int64_t w0 = dot_product(p2, p3, p);
            int64_t w1 = dot_product(p3, p1, p);
            int64_t w2 = dot_product(p1, p2, p);

            if (w0 >= 0 && w1 >= 0 && w2 >= 0) {
                put_pixel((Pixel){ x, y, 255, 255, 0, 255 }, display);
            }
        }
    }
}
