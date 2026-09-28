#include "display.h"

#include <float.h>
#include <intrin.h>

// globals
struct {
    Display display;
    ZBuffer zbuffer;
} g;

// returns pointer to display
Display* getDisplay() {
    return &g.display;
}

ZBuffer* getZBuffer() {
    return &g.zbuffer;
}

void put_pixel(const Pixel3D p, Display* display, ZBuffer* zbuffer) {
    if (p.pos.x >= RASTERIZER_WIDTH || p.pos.x < 0) {
        return;
    }
    if (p.pos.y >= RASTERIZER_HEIGHT || p.pos.y < 0) {
        return;
    }

    const uint32_t color = p.color.r << 24 | p.color.g << 16 | p.color.b << 8 | p.color.a;
    display->display[p.pos.y][p.pos.x] = color;
    zbuffer->zbuffer[p.pos.y][p.pos.x] = p.pos.z;
}

void clear_display(Display* display) {
    memset(display->display, 0, sizeof display->display);
}

void init_zbuffer(ZBuffer* zbuffer) {
    for (int y = 0; y < RASTERIZER_HEIGHT; y++) {
        for (int x = 0; x < RASTERIZER_WIDTH; x++) {
            zbuffer->zbuffer[y][x] = INFINITY;
        }
    }
}
