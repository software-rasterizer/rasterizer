#include "rasterizer.h"


// globals
struct {
    Display display;
} g;


// returns pointer to display
Display* getDisplay() {
    return &g.display;
}
