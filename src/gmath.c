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
