#include "display.h"

// globals
struct {
    Display display;
} g;

// returns pointer to display
Display* getDisplay() {
    return &g.display;
}

void put_pixel(const uint16_t x, const uint16_t y, const uint8_t r, const uint8_t g, const uint8_t b, const uint8_t a, Display* display) {
    if (x > RASTERIZER_WIDTH || x < 0) {
        return;
    }
    if (y > RASTERIZER_HEIGHT || y < 0) {
        return;
    }

    const uint32_t color = r << 24 | g << 16 | b << 8 | a;
    display->display[y][x] = color;
}
