#include "display.h"

// globals
struct {
    Display display;
} g;


// returns pointer to display
Display* getDisplay() {
    return &g.display;
}

void put_pixel(uint16_t x, uint16_t y, uint8_t r, uint8_t g, uint8_t b, uint8_t a) {
    if (x > RASTERIZER_WIDTH) {
        return;
    }
    if (y > RASTERIZER_HEIGHT) {
        return;
    }

    uint32_t color = r << 24 | g << 16 | b << 8 | a;

    Display display = *getDisplay();
    display.display[y][x] = color;
}