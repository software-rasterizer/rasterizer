#include "display.h"

// globals
struct {
    Display display;
} g;


// returns pointer to display
Display* getDisplay() {
    return &g.display;
}

void put_pixel(uint16_t x, uint16_t y, uint8_t r, uint8_t g, uint8_t b, uint8_t a, Display* display) {
    if (x > RASTERIZER_WIDTH || x < 0) {
        return;
    }
    if (y > RASTERIZER_HEIGHT || y < 0) {
        return;
    }

    uint32_t color = r << 24 | g << 16 | b << 8 | a;
    display->display[y][x] = color;
}
