#pragma once

#include "types.h"

Display* getDisplay();
ZBuffer* getZBuffer();

void put_pixel(Pixel3D p, Display* display, ZBuffer* zbuffer);
void clear_display(Display* display);
void init_zbuffer(ZBuffer* zbuffer);
