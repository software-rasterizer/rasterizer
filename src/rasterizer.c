#include "display.h"
#include "math.h"
#include "rasterizer.h"


void render_triangle(Point2D p1, Point2D p2, Point2D p3, Display* display) {
    // calculate bounding box
    const uint16_t minX = threeMin(p1.x, p2.x, p3.x);
    const uint16_t minY = threeMin(p1.y, p2.y, p3.y);
    const uint16_t maxX = threeMax(p1.x, p2.x, p3.x);
    const uint16_t maxY = threeMax(p1.y, p2.y, p3.y);

    const uint16_t height = maxY - minY;
    const uint16_t width = maxX - minX;

    // TODO: fill triangle


    return;
}