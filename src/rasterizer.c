#include "display.h"
#include "gmath.h"
#include "math.h"
#include "rasterizer.h"
#include "stdlib.h"
#include "tga.h"

#include <math.h>

#include "benchmark.h"
#include "textures.h"
#include "SDL3/SDL_timer.h"


void render_triangle(const RasterizerVertex a, RasterizerVertex b, RasterizerVertex c, Texture* tex, Display* display, ZBuffer* zbuffer) {
    // calculate bounding box
    uint16_t minX = (uint16_t) roundf(fminf(a.x, fminf(b.x, c.x)));
    uint16_t minY = (uint16_t) roundf(fminf(a.y, fminf(b.y, c.y)));
    uint16_t maxX = (uint16_t) roundf(fmaxf(a.x, fmaxf(b.x, c.x)));
    uint16_t maxY = (uint16_t) roundf(fmaxf(a.y, fmaxf(b.y, c.y)));

    // invalid triangle
    if (minX >= maxX || minY >= maxY) {
        return;
    }

    // clip to screen bounds
    minX = min16(RASTERIZER_WIDTH-1, max16(minX, 0));
    minY = min16(RASTERIZER_HEIGHT-1, max16(minY, 0));
    maxX = max16(0, min16(maxX, RASTERIZER_WIDTH - 1));
    maxY = max16(0, min16(maxY, RASTERIZER_HEIGHT - 1));

    // calculate area; division by 2 unnecessary
    int64_t area = edge_function(
        (Point2D){ (uint16_t) a.x, (uint16_t) a.y },
        (Point2D){ (uint16_t) b.x, (uint16_t) b.y },
        (Point2D){ (uint16_t) c.x, (uint16_t) c.y }
    );
    // ensure this is CCW for Pineda's to work
    if (area > 0) {
        const RasterizerVertex temp = b;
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
                (Point2D){ (uint16_t) a.x, (uint16_t) a.y },
                (Point2D){ (uint16_t) b.x, (uint16_t) b.y },
                (Point2D){ (uint16_t) c.x, (uint16_t) c.y },
                &u, &v, &w
            );

            const bool edge1tl = is_top_left(
                (Point2D){ (uint16_t) a.x, (uint16_t) a.y },
                (Point2D){ (uint16_t) b.x, (uint16_t) b.y },
                false
            );
            const bool edge2tl = is_top_left(
                (Point2D){ (uint16_t) b.x, (uint16_t) b.y },
                (Point2D){ (uint16_t) c.x, (uint16_t) c.y },
                false
            );
            const bool edge3tl = is_top_left(
                (Point2D){ (uint16_t) c.x, (uint16_t) c.y },
                (Point2D){ (uint16_t) a.x, (uint16_t) a.y },
                false
            );

            const bool inside_u = u > 0 || (u == 0 && edge1tl);
            const bool inside_v = v > 0 || (v == 0 && edge2tl);
            const bool inside_w = w > 0 || (w == 0 && edge3tl);

            // render if it's completely inside
            if (inside_u && inside_v && inside_w) {
                const double z = u * a.z + v * b.z + w * c.z;
                const double current_z = zbuffer->zbuffer[y][x];

                if (z <= current_z) {
                    const double iw = u * a.inv_w + v * b.inv_w + w * c.inv_w;
                    const double tu = (u * a.uv.x * a.inv_w + v * b.uv.x * b.inv_w + w * c.uv.x * c.inv_w) / iw;
                    const double tv = (u * a.uv.y * a.inv_w + v * b.uv.y * b.inv_w + w * c.uv.y * c.inv_w) / iw;

                    const uint32_t color = tex_sample(tex, tu, tv);

                    put_pixel((Pixel3D){
                        x,
                        y,
                        z,
                        color >> 24 & 0xff,
                        color >> 16 & 0xff,
                        color >> 8 & 0xff,
                        color & 0xff
                     }, display, zbuffer);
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

// clipping (not used)
Point3D* clip_triangle(Point3D* begin, Point3D* end) {
    /*Vec4 equations = {
        {0.f, 0.f, 1.f, 1.f}, // Z + W > 0
        {0.f, 0.f -1.f, 1.f} // -Z + W > 0
    };

    Point3D result[12];*/
}

// rendering pipeline
void render(
    Model* model,
    const Transform transform,
    Display* display,
    ZBuffer* zbuffer,
    const BoundingBox bbox
) {
    const float max_size = fmaxf(bbox.size.x, fmaxf(bbox.size.y, bbox.size.z));
    const float camera_z = max_size * Z_MULTIPLIER;

    const Mat4 model_mat = model_mat4(transform);
    const Mat4 camera = camera_mat4((Vec3){ 0, 0, camera_z }, bbox.center); // constants for now
    const Mat4 projection = perspective_mat(M_PI / 3.0f, (float) 16 / 9, 0.01f, 1000.0f); // M_PI / 3 is approx 60 deg
    const Mat4 viewport = viewport_mat4(RASTERIZER_WIDTH, RASTERIZER_HEIGHT);

    // benchmarks
    uint64_t tris = 0;
    const uint64_t freq = SDL_GetPerformanceFrequency();
    const uint64_t start = SDL_GetPerformanceCounter();

    // 3 fis per triangle
    for (int t = 0; t < model->mesh.tri_count; t += 3) {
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

        // go through pipeline
        // 1. model to world
        // 2. world to view
        // 3. view to clip
        // 4. clip to NDC
        // 5. NDC to screen
        const Vec4 proj0 = mul_mat_with_vec(projection, mul_mat_with_vec(camera, mul_mat_with_vec(model_mat, model0)));
        const Vec4 proj1 = mul_mat_with_vec(projection, mul_mat_with_vec(camera, mul_mat_with_vec(model_mat, model1)));
        const Vec4 proj2 = mul_mat_with_vec(projection, mul_mat_with_vec(camera, mul_mat_with_vec(model_mat, model2)));

        // check if any are behind camera
        if (proj0.w <= 0 || proj1.w <= 0 || proj2.w <= 0) {
            continue;
        }

        float inv_w0 = 1.0f / proj0.w;
        float inv_w1 = 1.0f / proj1.w;
        float inv_w2 = 1.0f / proj2.w;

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

        RasterizerVertex rv0 = { x0, y0, z0, inv_w0, tex0.x, tex0.y };
        RasterizerVertex rv1 = { x1, y1, z1, inv_w1, tex1.x, tex1.y };
        RasterizerVertex rv2 = { x2, y2, z2, inv_w2, tex2.x, tex2.y };

        render_triangle(rv0, rv1, rv2, &model->diffuse, display, zbuffer);
        tris++;
    }

    const uint64_t end = SDL_GetPerformanceCounter();
    double total_time = (double) (end - start) * 1000.0f / freq;
    record_triangles(tris, total_time);
}
