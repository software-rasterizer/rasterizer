#include "display.h"
#include "gmath.h"
#include "math.h"
#include "rasterizer.h"
#include "stdlib.h"
#include "tga.h"

#include <math.h>

#include "benchmark.h"
#include "SDL3/SDL_timer.h"


void render_triangle(const Pixel3D a, Pixel3D b, Pixel3D c, Display* display, ZBuffer* zbuffer) {
    // calculate bounding box
    uint16_t minX = three_min(a.pos.x, b.pos.x, c.pos.x);
    uint16_t minY = three_min(a.pos.y, b.pos.y, c.pos.y);
    uint16_t maxX = three_max(a.pos.x, b.pos.x, c.pos.x);
    uint16_t maxY = three_max(a.pos.y, b.pos.y, c.pos.y);

    // clip to screen bounds
    minX = max16(minX, 0);
    minY = max16(minY, 0);
    maxX = min16(maxX, RASTERIZER_WIDTH-1);
    maxY = min16(maxY, RASTERIZER_HEIGHT-1);

    // generate random colors
    const uint8_t red = rand() % 255;
    const uint8_t green = rand() % 255;
    const uint8_t blue = rand() % 255;

    // calculate area; division by 2 unnecessary
    int64_t area = edge_function(
        (Point2D){ a.pos.x, a.pos.y },
        (Point2D){ b.pos.x, b.pos.y },
        (Point2D){ c.pos.x, c.pos.y }
    );
    // ensure this is CCW for Pineda's to work
    if (area < 0) {
        const Pixel3D temp = b;
        b = c;
        c = temp;
        area = -area;
    }
    if (area == 0) return; // invalid/empty triangle

    for (uint16_t y = minY; y <= maxY; y++) {
        for (uint16_t x = minX; x <= maxX; x++) {
            // barycentric coordinates
            double u, v, w;
            barycentric(
                (Point2D){ x, y },
                (Point2D){ a.pos.x, a.pos.y },
                (Point2D){ b.pos.x, b.pos.y },
                (Point2D){ c.pos.x, c.pos.y },
                &u, &v, &w
            );

            // colors
            const uint8_t r_val = (uint8_t) (u * a.color.r + v * b.color.r + w * c.color.r);
            const uint8_t g_val = (uint8_t) (u * a.color.g + v * b.color.g + w * c.color.g);
            const uint8_t b_val = (uint8_t) (u * a.color.b + v * b.color.b + w * c.color.b);
            const uint8_t a_val = (uint8_t) (u * a.color.a + v * b.color.a + w * c.color.a);

            const bool edge1tl = is_top_left(
                (Point2D){ a.pos.x, a.pos.y },
                (Point2D){ b.pos.x, b.pos.y },
                false
            );
            const bool edge2tl = is_top_left(
                (Point2D){ b.pos.x, b.pos.y },
                (Point2D){ c.pos.x, c.pos.y },
                false
            );
            const bool edge3tl = is_top_left(
                (Point2D){ c.pos.x, c.pos.y },
                (Point2D){ a.pos.x, a.pos.y },
                false
            );

            const bool inside_u = u > 0 || (u == 0 && edge1tl);
            const bool inside_v = v > 0 || (v == 0 && edge2tl);
            const bool inside_w = w > 0 || (w == 0 && edge3tl);

            // render if it's completely inside
            if (inside_u && inside_v && inside_w) {
                const double z = u * a.pos.z + v * b.pos.z + w * c.pos.z;
                const double current_z = zbuffer->zbuffer[y][x];

                if (z <= current_z) {
                    put_pixel((Pixel3D){ x, y, z, red, green, blue, a_val }, display, zbuffer);
                }
            }
        }
    }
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

    if (bbox1.min.x < bbox2.min.x) max_bbox.min.x = bbox1.min.x;
    else max_bbox.min.x = bbox2.min.x;

    if (bbox1.min.y < bbox2.min.y) max_bbox.min.y = bbox1.min.y;
    else max_bbox.min.y = bbox2.min.y;

    if (bbox1.min.z < bbox2.min.z) max_bbox.min.z = bbox1.min.z;
    else max_bbox.min.z = bbox2.min.z;

    if (bbox1.max.x > bbox2.max.x) max_bbox.max.x = bbox1.max.x;
    else max_bbox.max.x = bbox2.max.x;

    if (bbox1.max.y > bbox2.max.y) max_bbox.max.y = bbox1.max.y;
    else max_bbox.max.y = bbox2.max.y;

    if (bbox1.max.z > bbox2.max.z) max_bbox.max.z = bbox1.max.z;
    else max_bbox.max.z = bbox2.max.z;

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
    const Vec3 up = { 0.0f, 1.0f, 0.0f }; // arbitrary up
    const Mat4 view = look_at(from, to, up);

    return view;
}

// 4. clip to ndc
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

// clipping
Point3D* clip_triangle(Point3D* begin, Point3D* end) {
    /*Vec4 equations = {
        {0.f, 0.f, 1.f, 1.f}, // Z + W > 0
        {0.f, 0.f -1.f, 1.f} // -Z + W > 0
    };

    Point3D result[12];*/
}

// rendering pipeline
void render(
    const ObjMesh* mesh,
    const Transform transform,
    Display* display,
    ZBuffer* zbuffer,
    const BoundingBox bbox
) {
    const float max_size = fmaxf(bbox.size.x, fmaxf(bbox.size.y, bbox.size.z));
    const float camera_z = max_size * Z_MULTIPLIER;

    const Mat4 model = model_mat4(transform);
    const Mat4 camera = camera_mat4((Vec3){ 0, 0, camera_z }, bbox.center); // constants for now
    const Mat4 projection = perspective_mat(M_PI / 3.0f, (float) 16 / 9, 0.01f, 10.0f); // M_PI / 3 is approx 60 deg
    const Mat4 viewport = viewport_mat4(RASTERIZER_WIDTH, RASTERIZER_HEIGHT);

    // benchmarks
    uint64_t tris = 0;
    const uint64_t freq = SDL_GetPerformanceFrequency();
    const uint64_t start = SDL_GetPerformanceCounter();

    // 3 fis per triangle
    for (int t = 0; t < mesh->tri_count; t += 3) {
        // grab face indices
        const FaceIndex fi0 = mesh->triangles[t];
        const FaceIndex fi1 = mesh->triangles[t + 1];
        const FaceIndex fi2 = mesh->triangles[t + 2];

        // model space, 1-based index
        const Vec4 model0 = mesh->positions[fi0.v - 1];
        const Vec4 model1 = mesh->positions[fi1.v - 1];
        const Vec4 model2 = mesh->positions[fi2.v - 1];

        // go through pipeline
        // 1. model to world
        // 2. world to view
        // 3. view to clip
        // 4. clip to NDC
        // 5. NDC to screen
        const Vec4 proj0 = mul_mat_with_vec(projection, mul_mat_with_vec(camera, mul_mat_with_vec(model, model0)));
        const Vec4 proj1 = mul_mat_with_vec(projection, mul_mat_with_vec(camera, mul_mat_with_vec(model, model1)));
        const Vec4 proj2 = mul_mat_with_vec(projection, mul_mat_with_vec(camera, mul_mat_with_vec(model, model2)));

        // check if any are behind camera
        if (proj0.w <= 0 || proj1.w <= 0 || proj2.w <= 0) {
            continue;
        }

        // 3 vertices
        Vec4 screen0 = mul_mat_with_vec(viewport, perspective_vec(proj0));
        Vec4 screen1 = mul_mat_with_vec(viewport, perspective_vec(proj1));
        Vec4 screen2 = mul_mat_with_vec(viewport, perspective_vec(proj2));

        int16_t x0 = (int16_t) roundf(screen0.x);
        int16_t x1 = (int16_t) roundf(screen1.x);
        int16_t x2 = (int16_t) roundf(screen2.x);
        int16_t y0 = (int16_t) roundf(screen0.y);
        int16_t y1 = (int16_t) roundf(screen1.y);
        int16_t y2 = (int16_t) roundf(screen2.y);
        float z0 = screen0.z;
        float z1 = screen1.z;
        float z2 = screen2.z;

        // TODO: map from texture
        Pixel3D p0 = {
            x0 > 0 ? (uint16_t) x0 : 0,
            y0 > 0 ? (uint16_t) y0 : 0,
            z0,
            255, 0, 0, 255
        };
        Pixel3D p1 = {
            x1 > 0 ? (uint16_t) x1 : 0,
            y1 > 0 ? (uint16_t) y1 : 0,
            z1,
            255, 0, 0, 255
        };
        Pixel3D p2 = {
            x2 > 0 ? (uint16_t) x2 : 0,
            y2 > 0 ? (uint16_t) y2 : 0,
            z2,
            255, 0, 0, 255
        };

        render_triangle(p0, p1, p2, display, zbuffer);
        tris++;
    }

    const uint64_t end = SDL_GetPerformanceCounter();
    double total_time = (double) (end - start) * 1000.0f / freq;
    record_triangles(tris, total_time);
}
