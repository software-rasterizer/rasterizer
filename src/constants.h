#pragma once

// config variables
#define RASTERIZER_WIDTH 1280
#define RASTERIZER_HEIGHT 720
#define ADDITIONAL_Z (-1.0f)
#define M_PI 3.14159265358979323846264
#define FONT_PATH "RobotoMono.ttf"

// multithreading
#define TILE_WIDTH 64  // has to be multiple of 8
#define TILE_HEIGHT 32
#define MAX_THREADS 64
#define MAX_MODELS 64

// benchmark
#define SAMPLE_SIZE 16384
#define WINDOW_MS 500.0         // last x milliseconds for window
#define WINDOW_CAP 4096         // cap windows for rolling window
#define PERCENTILE_INTERVAL 30  // recalc p95 and p99 every x frames
#define SPINUP_TIME 1000.0      // in miliseconds
