#pragma once

#include <stdint.h>
#include "types.h"

Display* getDisplay();

void put_pixel(uint16_t x, uint16_t y, uint8_t r, uint8_t g, uint8_t b, uint8_t a, Display* display);
