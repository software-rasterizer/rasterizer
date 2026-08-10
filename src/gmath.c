#include "gmath.h"

// calculates whether c is on right or left of a <-> b
// left -> c > 0; right -> c < 0; on line -> c = 0
// the result of this is 2 * area
int64_t cross_product(const Point2D a, const Point2D b, const Point2D c) {
    int32_t bax = b.x - a.x;
    int32_t bay = b.y - a.y;
    int32_t cax = c.x - a.x;
    int32_t cay = c.y - a.y;

    return bax * cay - bay * cax;
}


// calculate barycentric coordinates based on
void barycentric(Point2D p, Point2D a, Point2D b, Point2D c, double* u, double* v, double* w) {
    int64_t area_abc = cross_product(a, b, c);
    int64_t area_pbc = cross_product(p, b, c);
    int64_t area_pca = cross_product(p, c, a);
    int64_t area_pab = cross_product(p, a, b);

    double inverseArea = 1 / (double) area_abc;
    *u = area_pbc * inverseArea;
    *v = area_pca * inverseArea;
    *w = area_pab * inverseArea;
}


bool is_top_left(Point2D a, Point2D b, bool clockwise) {
    bool isTopEdge = a.y == b.y && clockwise ? b.x > a.x : b.x < a.x; // same y, b right of a
    bool isLeftEdge = clockwise ? b.y > a.y : b.y < a.y;

    return isTopEdge || isLeftEdge;
};

