#pragma once

#include <stdint.h>
#include "constants.h"


// 2D
typedef struct {
    uint32_t display[RASTERIZER_HEIGHT][RASTERIZER_WIDTH];
    // colors will be stored as hex, i.e. 0xFFFFFFFF; the last FF is opacity (FF = 100% visible, 00 = transparent)
} Display;

typedef struct {
    double zbuffer[RASTERIZER_HEIGHT][RASTERIZER_WIDTH];
} ZBuffer;

typedef struct {
    int32_t x;
    int32_t y;
} Point2D;

typedef struct {
    uint16_t x;
    uint16_t y;
    double z;
} Point3D;

typedef struct {
    uint8_t r;
    uint8_t g;
    uint8_t b;
    uint8_t a;
} RGBAColor;

typedef struct {
    Point2D pos;
    RGBAColor color;
} Pixel;

// with depth
typedef struct {
    Point3D pos;
    RGBAColor color;
} Pixel3D;

// math structs
typedef struct {
    float x, y;
} Vec2;

typedef struct {
    float x, y, z;
} Vec3;

typedef struct {
    float x, y, z, w;
} Vec4;

// used for norm transforms
typedef struct {
    float m[3][3];
} Mat3;

// model view and projection
typedef struct {
    float m[4][4]; //2d
} Mat4;

// obj structs
// use 0 as absent for v, vt, vn
typedef struct {
    int32_t v;
    int32_t vt;
    int32_t vn;
} FaceIndex;

typedef struct {
    Vec4* positions;
    Vec3* textureCoords;
    Vec3* normals;
    FaceIndex* triangles;

    size_t pos_count, pos_cap;
    size_t tex_count, tex_cap;
    size_t norm_count, norm_cap;
    size_t tri_count, tri_cap;
} ObjMesh;

// projections

typedef struct {
    Vec3 pos;
    Vec3 rot;
    Vec3 scale;
} Transform;

// 3D
typedef struct {
    Vec3 min;
    Vec3 max;
    Vec3 center;
    Vec3 size;
} BoundingBox;


//textures

typedef struct {
    uint32_t* pixels;
    uint16_t w, h;
} Texture;

typedef struct {
    float x, y, z, inv_w;
    Vec2 uv; // u v for sampling
} RasterizerVertex;

// model

typedef struct {
    Texture diffuse;
    ObjMesh mesh;
} Model;

// benchmarks

// collect data for one frame
typedef struct {
    double ft;
    uint64_t tris;
} WinSample;

typedef struct {
    double avg_fps;
    double avg_ft;
    double min_ft;
    double max_ft;
    double min_fps;
    double max_fps;
    uint64_t frames;
    uint64_t sample_count;
    double avg_tps;
    uint64_t tri_count;
    double p95;
    double p99;
    double current_fps;
    double current_ft;
    double current_tps;
} BenchmarkResults;

// logging

typedef struct {
    uint64_t* hash;
    double* ft;
    size_t count, cap;
} SampleLog;
