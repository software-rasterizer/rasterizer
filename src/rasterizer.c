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
    int64_t area = edge_function(a.pos, b.pos, c.pos);
    // ensure this is CCW for Pineda's to work
    if (area < 0) {
        const Pixel temp = b;
        b = c;
        c = temp;
        area = -area;
    }
    if (area == 0) return;  // invalid/empty triangle

    for (uint16_t y = minY; y <= maxY; y++) {
        for (uint16_t x = minX; x <= maxX; x++) {
            Point2D p = { x, y };
            // barycentric coordinates
            double u, v, w;
            barycentric((Point2D){x, y}, a.pos, b.pos, c.pos, &u, &v, &w);

            // colors
            uint8_t rVal = (uint8_t)(u * a.color.r + v * b.color.r + w * c.color.r);
            uint8_t gVal = (uint8_t)(u * a.color.g + v * b.color.g + w * c.color.g);
            uint8_t bVal = (uint8_t)(u * a.color.b + v * b.color.b + w * c.color.b);

            bool edge1tl = is_top_left(a.pos, b.pos, false);
            bool edge2tl = is_top_left(b.pos, c.pos, false);
            bool edge3tl = is_top_left(c.pos, a.pos, false);

            bool insideU = u > 0 || (u == 0 && edge1tl);
            bool insideV = v > 0 || (v == 0 && edge2tl);
            bool insideW = w > 0 || (w == 0 && edge3tl);

            // render if it's completely inside
            if (insideU && insideV && insideW) {
                put_pixel((Pixel){ x, y, rVal, gVal, bVal, 255 }, display);
            }
        }
    }
}
