#include "benchmark.h"
#include "display.h"
#include "gmath.h"
#include "rasterizer.h"
#include "stdlib.h"
#include "textures.h"

#include <math.h>
#include <immintrin.h>
#include "threadpool.h"
#include "SDL3/SDL_atomic.h"
#include "SDL3/SDL_cpuinfo.h"
#include "SDL3/SDL_timer.h"


uint8_t inside_frustum(const Vec4 p) {
    uint8_t inside = 0;
    if (p.x < -p.w) inside |= 1 << 0;
    if (p.x > p.w) inside |= 1 << 1;
    if (p.y < -p.w) inside |= 1 << 2;
    if (p.y > p.w) inside |= 1 << 3;
    if (p.z < -p.w) inside |= 1 << 4;
    if (p.z > p.w) inside |= 1 << 5;
    return inside;
}

static int32_t clamp32(const int32_t v, const int32_t lo, const int32_t hi) {
    return v < lo ? lo : v > hi ? hi : v;
}

// get triangle bbox, write to pointers
static bool triangle_bounds(
    const RasterizerVertex* a,
    const RasterizerVertex* b,
    const RasterizerVertex* c,
    int32_t* outMinX,
    int32_t* outMinY,
    int32_t* outMaxX,
    int32_t* outMaxY,
    int64_t* outArea
) {
    // calculate bounding box
    const int32_t minX = (int32_t) roundf(fminf(a->x, fminf(b->x, c->x)));
    const int32_t minY = (int32_t) roundf(fminf(a->y, fminf(b->y, c->y)));
    const int32_t maxX = (int32_t) roundf(fmaxf(a->x, fmaxf(b->x, c->x)));
    const int32_t maxY = (int32_t) roundf(fmaxf(a->y, fmaxf(b->y, c->y)));

    // invalid triangle
    if (minX >= maxX || minY >= maxY || maxX < 0 || maxY < 0 || minX > RASTERIZER_WIDTH - 1 || minY > RASTERIZER_HEIGHT - 1) {
        return false;
    }

    // calculate area; division by 2 unnecessary
    const int64_t area = edge_function(
        (Point2D){ (int32_t) roundf(a->x), (int32_t) roundf(a->y) },
        (Point2D){ (int32_t) roundf(b->x), (int32_t) roundf(b->y) },
        (Point2D){ (int32_t) roundf(c->x), (int32_t) roundf(c->y) }
    );
    // backface culling
    if (area >= 0) return false; // invalid/empty triangle

    // clip to screen bounds
    *outMinX = clamp32(minX, 0, RASTERIZER_WIDTH - 1);
    *outMinY = clamp32(minY, 0, RASTERIZER_HEIGHT - 1);
    *outMaxX = clamp32(maxX, 0, RASTERIZER_WIDTH - 1);
    *outMaxY = clamp32(maxY, 0, RASTERIZER_HEIGHT - 1);
    *outArea = area;
    return true;
}

// rasterize a triangle
static void rasterize_triangle(
    const RasterizerVertex a,
    const RasterizerVertex b,
    const RasterizerVertex c,
    const Texture* tex,
    Display* display,
    ZBuffer* zbuffer,
    const int32_t clipX0,
    const int32_t clipY0,
    const int32_t clipX1,
    const int32_t clipY1
) {
    int32_t minX, minY, maxX, maxY;
    int64_t area;

    if (!triangle_bounds(&a, &b, &c, &minX, &minY, &maxX, &maxY, &area)) return;

    // clip to tile
    if (minX < clipX0) minX = clipX0;
    if (minY < clipY0) minY = clipY0;
    if (maxX > clipX1) maxX = clipX1;
    if (maxY > clipY1) maxY = clipY1;
    if (minX > maxX || minY > maxY) return;

    const Point2D pa = { (int32_t) roundf(a.x), (int32_t) roundf(a.y) };
    const Point2D pb = { (int32_t) roundf(b.x), (int32_t) roundf(b.y) };
    const Point2D pc = { (int32_t) roundf(c.x), (int32_t) roundf(c.y) };

    const uint8_t stride = 8;
    // calculate edge steps
    const int32_t X0 = pc.y - pb.y, Y0 = pb.x - pc.x;  // edge BC = u
    const int32_t X1 = pa.y - pc.y, Y1 = pc.x - pa.x;  // edge CA = v
    const int32_t X2 = pb.y - pa.y, Y2 = pa.x - pb.x;  // edge AB = w

    // calculate all edges at top left of bbox
    int32_t w0_row = X0 * (minX - pb.x) + Y0 * (minY - pb.y);
    int32_t w1_row = X1 * (minX - pc.x) + Y1 * (minY - pc.y);
    int32_t w2_row = X2 * (minX - pa.x) + Y2 * (minY - pa.y);

    const bool edge1tl = is_top_left(pa, pb, false);
    const bool edge2tl = is_top_left(pb, pc, false);
    const bool edge3tl = is_top_left(pc, pa,false);
    // remove 1 from edge value if its not top left, render on TL
    int32_t w0b = w0_row - (edge2tl ? 0 : 1);
    int32_t w1b = w1_row - (edge3tl ? 0 : 1);
    int32_t w2b = w2_row - (edge1tl ? 0 : 1);

    const float inv_area = 1.f / (float) -area;
    // use inv_w instead since that is already saved, larger is closer
    const float inv_wa = a.inv_w * inv_area;
    const float inv_wb = b.inv_w * inv_area;
    const float inv_wc = c.inv_w * inv_area;
    const float uvxa = a.uv.x * inv_area, uvya = a.uv.y * inv_area;
    const float uvxb = b.uv.x * inv_area, uvyb = b.uv.y * inv_area;
    const float uvxc = c.uv.x * inv_area, uvyc = c.uv.y * inv_area;

    // SIMD stuff
    __m256i lane = _mm256_setr_epi32(0,1,2,3,4,5,6,7);
    __m256i offset0 = _mm256_mullo_epi32(_mm256_set1_epi32(X0), lane); // 0, X0, 2X0, etc
    __m256i offset1 = _mm256_mullo_epi32(_mm256_set1_epi32(X1), lane);
    __m256i offset2 = _mm256_mullo_epi32(_mm256_set1_epi32(X2), lane);
    // length of 8 block
    __m256i step0 = _mm256_set1_epi32(stride * X0);
    __m256i step1 = _mm256_set1_epi32(stride * X1);
    __m256i step2 = _mm256_set1_epi32(stride * X2);

    for (int32_t y = minY; y <= maxY; y++) {
        int32_t w0_batch = w0_row;
        int32_t w1_batch = w1_row;
        int32_t w2_batch = w2_row;

        // build 8 lanes for pixels
        __m256i e0 = _mm256_add_epi32(_mm256_set1_epi32(w0b), offset0);
        __m256i e1 = _mm256_add_epi32(_mm256_set1_epi32(w1b), offset1);
        __m256i e2 = _mm256_add_epi32(_mm256_set1_epi32(w2b), offset2);

        for (int32_t x = minX; x <= maxX; x += stride) {
            // check if anyone negative sign is there
            __m256i neg = _mm256_or_si256(_mm256_or_si256(e0, e1), e2);
            uint8_t sign_bits = _mm256_movemask_ps(_mm256_castsi256_ps(neg));
            uint16_t mask = ~sign_bits & 0xFF;
            int32_t remaining = maxX - x + 1;

            if (remaining < 8) {
                // clip to remaining
                mask &= (1 << remaining) - 1;
            }

            while (mask) {
                const int8_t k = __builtin_ctz(mask);
                mask &= mask - 1;

                // calculate current ws
                const int32_t w0 = w0_batch + k * X0;
                const int32_t w1 = w1_batch + k * X1;
                const int32_t w2 = w2_batch + k * X2;
                const uint32_t current_x = x + k; // current x

                // render if it's completely inside
                const float inv_w = (float) w0 * inv_wa + (float) w1 * inv_wb + (float) w2 * inv_wc;
                const float current_inv_w = zbuffer->zbuffer[y][current_x];

                if (inv_w >= current_inv_w) {
                    const float tu = uvxa * (float) w0 + uvxb * (float) w1 + uvxc * (float) w2;
                    const float tv = uvya * (float) w0 + uvyb * (float) w1 + uvyc * (float) w2;
                    const uint32_t color = tex_sample(tex, tu, tv);

                    put_pixel((Pixel3D){
                        current_x,
                        y,
                        inv_w,
                        color >> 24 & 0xff,
                        color >> 16 & 0xff,
                        color >> 8 & 0xff,
                        color & 0xff
                     }, display, zbuffer);
                }
            }

            // move by 8 pixels
            e0 = _mm256_add_epi32(e0, step0);
            e1 = _mm256_add_epi32(e1, step1);
            e2 = _mm256_add_epi32(e2, step2);
            w0_batch += stride * X0; w1_batch += stride * X1; w2_batch += stride * X2;
        }

        w0_row += Y0; w1_row += Y1; w2_row += Y2; // interpolation
        w0b += Y0; w1b += Y1; w2b += Y2; // coverage testing
    }
}

// helper for -t option
void render_triangle(const RasterizerVertex a, const RasterizerVertex b, const RasterizerVertex c, Texture* tex, Display* display, ZBuffer* zbuffer) {
    rasterize_triangle(a, b, c, tex, display, zbuffer, 0, 0, RASTERIZER_WIDTH - 1, RASTERIZER_HEIGHT - 1);
}

void center_bounding_box(BoundingBox* box) {
    box->center.x = (box->max.x + box->min.x) * 0.5f;
    box->center.y = (box->max.y + box->min.y) * 0.5f;
    box->center.z = (box->max.z + box->min.z) * 0.5f;
    box->size.x = box->max.x - box->min.x;
    box->size.y = box->max.y - box->min.y;
    box->size.z = box->max.z - box->min.z;
}

BoundingBox get_max_bounding_max(ObjMesh* mesh1, const BoundingBox bbox2) {
    BoundingBox max_bbox;
    const BoundingBox bbox1 = calculate_bounding_box(mesh1);

    max_bbox.min.x = bbox1.min.x < bbox2.min.x ? bbox1.min.x : bbox2.min.x;
    max_bbox.min.y = bbox1.min.y < bbox2.min.y ? bbox1.min.y : bbox2.min.y;
    max_bbox.min.z = bbox1.min.z < bbox2.min.z ? bbox1.min.z : bbox2.min.z;
    max_bbox.max.x = bbox1.max.x > bbox2.max.x ? bbox1.max.x : bbox2.max.x;
    max_bbox.max.y = bbox1.max.y > bbox2.max.y ? bbox1.max.y : bbox2.max.y;
    max_bbox.max.z = bbox1.max.z > bbox2.max.z ? bbox1.max.z : bbox2.max.z;

    center_bounding_box(&max_bbox);

    return max_bbox;
}

// calc bbox, fairly inefficient
BoundingBox calculate_bounding_box(ObjMesh* mesh) {
    BoundingBox box = { 0 };
    if (mesh->tri_count == 0) return box;

    box.min = box.max = (Vec3){ mesh->positions[0].x, mesh->positions[0].y, mesh->positions[0].z };

    for (int i = 0; i < mesh->pos_count; i++) {
        const Vec4 pos = mesh->positions[i];

        if (pos.x > box.max.x) box.max.x = pos.x;
        if (pos.x < box.min.x) box.min.x = pos.x;
        if (pos.y > box.max.y) box.max.y = pos.y;
        if (pos.y < box.min.y) box.min.y = pos.y;
        if (pos.z > box.max.z) box.max.z = pos.z;
        if (pos.z < box.min.z) box.min.z = pos.z;
    }

    center_bounding_box(&box);

    return box;
}

// 1. model to world
// model = S * R * T
Mat4 model_mat4(const Transform t) {
    // scale
    const Mat4 s = scale_mat(t.scale.x, t.scale.y, t.scale.z, 1);

    // rotation
    const Mat4 rx = rotate_x(t.rot.x);
    const Mat4 ry = rotate_y(t.rot.y);
    const Mat4 rz = rotate_z(t.rot.z);
    // mul Rx * Ry * Rz
    const Mat4 r = mul_mat(mul_mat(rx, ry), rz);

    // translation
    const Mat4 tr = translate(t.pos);

    return mul_mat(mul_mat(s, r), tr);
}

// 2. world to view/camera-space
Mat4 camera_mat4(const Vec3 from, const Vec3 to) {
    const Vec3 up = { 0.0f, 1.0f, 0.0f }; // arbitrary up, treat Y as up
    const Mat4 view = look_at(from, to, up);

    return view;
}

// 5. NDC to screen
Mat4 viewport_mat4(const float width, const float height) {
    Mat4 m = identity();

    m.m[0][0] = width * 0.5f;
    m.m[1][1] = -height * 0.5f;
    m.m[2][2] = 1.0f;
    m.m[3][0] = width * 0.5f;
    m.m[3][1] = height * 0.5f;
    m.m[3][2] = 0.0f;

    return m;
}

/*
 * multithreaded rendering pipeline with tile bining
 *
 * phase A, split by triangle: every thread transforms and culls a contiguous range of triangles and drops each
 *   survivor into the per-thread bins of all screen tiles its bounding box touches
 * phase B, split by tile: threads grab tiles off an atomic counter and rasterize that tile's triangles, reading the
 *   bins of thread 0, 1, 2, ... in order. Ranges are contiguous and bins are read in thread order, so every tile sees
 *   triangles in the original submission order and output matches the original rasterizer
 */

// calculate tile count
#define TILES_X ((RASTERIZER_WIDTH + TILE_WIDTH - 1) / TILE_WIDTH)
#define TILES_Y ((RASTERIZER_HEIGHT + TILE_HEIGHT - 1) / TILE_HEIGHT)
#define TILE_COUNT (TILES_X * TILES_Y)

// one triangle
typedef struct {
    RasterizerVertex v[3];
    const Texture* tex;
} BinnedTriangle;

typedef struct {
    uint32_t* idx; // indices into the owning thread's triangle array
    uint32_t count, cap;
} Bin;

typedef struct {
    BinnedTriangle* tris;
    size_t tri_count, tri_cap;
    uint64_t submitted; // triangles after frustum culling
    Bin bins[TILE_COUNT];
} ThreadBins;

typedef struct {
    Model* models;
    int model_count;
    size_t tri_offsets[MAX_MODELS + 1]; // prefix sum of triangle counts, global triangle index space
    Mat4 combined;
    Mat4 viewport;
    Display* display;
    ZBuffer* zbuffer;
    SDL_AtomicInt next_tile;
} FrameContext;

static int requested_threads = 0; // one per logical core by default, in this case 8
static ThreadBins** thread_bins = nullptr;
static int thread_bins_count = 0;

void rasterizer_set_thread_count(const int count) {
    requested_threads = count;
}

static void ensure_threads(void) {
    int wanted = requested_threads > 0 ? requested_threads : SDL_GetNumLogicalCPUCores();
    if (wanted < 1) wanted = 1;
    if (wanted > MAX_THREADS) wanted = MAX_THREADS;

    if (thread_bins != nullptr && thread_bins_count == wanted) return;

    rasterizer_shutdown();
    tp_init(wanted);

    thread_bins = calloc(wanted, sizeof(ThreadBins*));
    for (int i = 0; i < wanted; i++) {
        thread_bins[i] = calloc(1, sizeof(ThreadBins));
    }
    thread_bins_count = wanted;
}

void rasterizer_shutdown(void) {
    if (thread_bins != nullptr) {
        for (int i = 0; i < thread_bins_count; i++) {
            ThreadBins* tb = thread_bins[i];
            for (int b = 0; b < TILE_COUNT; b++) free(tb->bins[b].idx);
            free(tb->tris);
            free(tb);
        }
        free(thread_bins);
        thread_bins = nullptr;
        thread_bins_count = 0;
    }
    tp_shutdown();
}

static void bin_push(Bin* bin, const uint32_t value) {
    if (bin->count == bin->cap) {
        bin->cap = bin->cap ? bin->cap * 2 : 256;
        bin->idx = realloc(bin->idx, bin->cap * sizeof(uint32_t));
    }
    bin->idx[bin->count++] = value;
}

// phase A
static void geometry_worker(void* ctx_ptr, const int thread_idx, const int thread_count) {
    FrameContext* ctx = ctx_ptr;
    ThreadBins* tb = thread_bins[thread_idx];

    for (int b = 0; b < TILE_COUNT; b++) tb->bins[b].count = 0;
    tb->tri_count = 0;
    tb->submitted = 0;

    const size_t total = ctx->tri_offsets[ctx->model_count];
    const size_t start = total * thread_idx / thread_count;
    const size_t end = total * (thread_idx + 1) / thread_count;
    if (start >= end) return;

    // worst case all triangles survive
    if (tb->tri_cap < end - start) {
        tb->tri_cap = end - start;
        tb->tris = realloc(tb->tris, tb->tri_cap * sizeof(BinnedTriangle));
    }

    const Mat4 combined = ctx->combined;
    const Mat4 viewport = ctx->viewport;

    for (int m = 0; m < ctx->model_count; m++) {
        const size_t model_start = ctx->tri_offsets[m];
        const size_t model_end = ctx->tri_offsets[m + 1];
        if (model_end <= start || model_start >= end) continue;

        const Model* model = &ctx->models[m];
        const size_t first = (start > model_start ? start : model_start) - model_start;
        const size_t last = (end < model_end ? end : model_end) - model_start;

        // 3 fis per triangle
        for (size_t tri = first; tri < last; tri++) {
            const size_t t = tri * 3;

            // grab face indices
            const FaceIndex fi0 = model->mesh.triangles[t];
            const FaceIndex fi1 = model->mesh.triangles[t + 1];
            const FaceIndex fi2 = model->mesh.triangles[t + 2];

            const Vec3 tex0 = fi0.vt != 0 ? model->mesh.textureCoords[fi0.vt - 1] : (Vec3){ 0 };
            const Vec3 tex1 = fi1.vt != 0 ? model->mesh.textureCoords[fi1.vt - 1] : (Vec3){ 0 };
            const Vec3 tex2 = fi2.vt != 0 ? model->mesh.textureCoords[fi2.vt - 1] : (Vec3){ 0 };

            // model space, 1-based index
            const Vec4 model0 = model->mesh.positions[fi0.v - 1];
            const Vec4 model1 = model->mesh.positions[fi1.v - 1];
            const Vec4 model2 = model->mesh.positions[fi2.v - 1];

            // go through pipeline (until clip space here)
            const Vec4 proj0 = mul_mat_with_vec(combined, model0);
            const Vec4 proj1 = mul_mat_with_vec(combined, model1);
            const Vec4 proj2 = mul_mat_with_vec(combined, model2);

            // frustum culling before perspective divide; all 3 are outside the same plane
            if (inside_frustum(proj0) & inside_frustum(proj1) & inside_frustum(proj2)) {
                continue;
            }

            // check if any are behind camera
            if (proj0.w <= 0.01 || proj1.w <= 0.01 || proj2.w <= 0.01) {
                continue;
            }

            const float inv_w0 = 1.0f / proj0.w;
            const float inv_w1 = 1.0f / proj1.w;
            const float inv_w2 = 1.0f / proj2.w;

            // 3 vertices
            const Vec4 screen0 = mul_mat_with_vec(viewport, perspective_vec(proj0, inv_w0));
            const Vec4 screen1 = mul_mat_with_vec(viewport, perspective_vec(proj1, inv_w1));
            const Vec4 screen2 = mul_mat_with_vec(viewport, perspective_vec(proj2, inv_w2));

            const RasterizerVertex rv0 = { screen0.x, screen0.y, screen0.z, inv_w0, tex0.x, tex0.y };
            const RasterizerVertex rv1 = { screen1.x, screen1.y, screen1.z, inv_w1, tex1.x, tex1.y };
            const RasterizerVertex rv2 = { screen2.x, screen2.y, screen2.z, inv_w2, tex2.x, tex2.y };
            tb->submitted++;

            // discard invalid triangles (backface or too small)
            int32_t minX, minY, maxX, maxY;
            int64_t area;
            if (!triangle_bounds(&rv0, &rv1, &rv2, &minX, &minY, &maxX, &maxY, &area)) {
                continue;
            }

            const uint32_t local = (uint32_t) tb->tri_count++;
            tb->tris[local] = (BinnedTriangle){ { rv0, rv1, rv2 }, &model->diffuse };

            const int32_t tx0 = minX / TILE_WIDTH, tx1 = maxX / TILE_WIDTH;
            const int32_t ty0 = minY / TILE_HEIGHT, ty1 = maxY / TILE_HEIGHT;
            for (int32_t ty = ty0; ty <= ty1; ty++) {
                for (int32_t tx = tx0; tx <= tx1; tx++) {
                    bin_push(&tb->bins[ty * TILES_X + tx], local);
                }
            }
        }
    }
}

// phase B
static void rasterization_worker(void* ctx_ptr, const int thread_idx, const int thread_count) {
    (void) thread_idx;
    FrameContext* ctx = ctx_ptr;

    for (;;) {
        const int tile = SDL_AddAtomicInt(&ctx->next_tile, 1);
        if (tile >= TILE_COUNT) break;

        const int32_t x0 = (tile % TILES_X) * TILE_WIDTH;
        const int32_t y0 = (tile / TILES_X) * TILE_HEIGHT;
        const int32_t x1 = clamp32(x0 + TILE_WIDTH - 1, 0, RASTERIZER_WIDTH - 1);
        const int32_t y1 = clamp32(y0 + TILE_HEIGHT - 1, 0, RASTERIZER_HEIGHT - 1);

        // submission order: thread 0's triangles first, then thread 1's, ...
        for (int t = 0; t < thread_count; t++) {
            const ThreadBins* tb = thread_bins[t];
            const Bin* bin = &tb->bins[tile];
            for (uint32_t i = 0; i < bin->count; i++) {
                const BinnedTriangle* bt = &tb->tris[bin->idx[i]];
                rasterize_triangle(bt->v[0], bt->v[1], bt->v[2], bt->tex, ctx->display, ctx->zbuffer, x0, y0, x1, y1);
            }
        }
    }
}

// rendering pipeline
void render(
    Model* models,
    const int model_count,
    const Transform transform,
    Display* display,
    ZBuffer* zbuffer,
    const BoundingBox bbox
) {
    if (model_count <= 0) return;
    ensure_threads();

    const float max_size = fmaxf(bbox.size.x, fmaxf(bbox.size.y, bbox.size.z));
    const float camera_z = max_size;

    // compute once per frame
    const Mat4 model_mat = model_mat4(transform);
    const Mat4 camera = camera_mat4((Vec3){ 0, 0, camera_z }, bbox.center); // constants for now
    const Mat4 projection = perspective_mat(M_PI / 3.0f, 16.f / 9.f, 0.01f, 100.0f); // M_PI / 3 is approx 60 deg

    static FrameContext ctx; // allocate on the heap
    ctx.models = models;
    ctx.model_count = model_count > MAX_MODELS ? MAX_MODELS : model_count;
    ctx.combined = mul_mat(mul_mat(model_mat, camera), projection);
    ctx.viewport = viewport_mat4(RASTERIZER_WIDTH, RASTERIZER_HEIGHT);
    ctx.display = display;
    ctx.zbuffer = zbuffer;
    ctx.tri_offsets[0] = 0;
    for (int m = 0; m < ctx.model_count; m++) {
        ctx.tri_offsets[m + 1] = ctx.tri_offsets[m] + models[m].mesh.tri_count / 3;
    }
    SDL_SetAtomicInt(&ctx.next_tile, 0);

    // benchmarks
    const uint64_t freq = SDL_GetPerformanceFrequency();
    const uint64_t start = SDL_GetPerformanceCounter();

    // first transform then rasterize
    tp_run(geometry_worker, &ctx);
    tp_run(rasterization_worker, &ctx);

    const uint64_t end = SDL_GetPerformanceCounter();

    uint64_t tris = 0;
    for (int t = 0; t < thread_bins_count; t++) tris += thread_bins[t]->submitted;

    const double total_time = (double) (end - start) * 1000.0f / freq;
    record_triangles(tris, total_time);
}
