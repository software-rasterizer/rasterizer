#include "display.h"
#include "gmath.h"
#include "math.h"
#include "rasterizer.h"

#include <math.h>
#include <stdio.h>


void render_triangle(Pixel a, Pixel b, Pixel c, Display* display) {
    // calculate bounding box
    const uint16_t minX = threeMin(a.pos.x, b.pos.x, c.pos.x);
    const uint16_t minY = threeMin(a.pos.y, b.pos.y, c.pos.y);
    const uint16_t maxX = threeMax(a.pos.x, b.pos.x, c.pos.x);
    const uint16_t maxY = threeMax(a.pos.y, b.pos.y, c.pos.y);

    // calculate area; division by 2 unnecessary
    int64_t area = edge_function(a.pos, b.pos, c.pos);
    // ensure this is CCW for Pineda's to work
    if (area < 0) {
        const Pixel temp = b;
        b = c;
        c = temp;
        area = -area;
    }
    if (area == 0) return; // invalid/empty triangle

    for (uint16_t y = minY; y <= maxY; y++) {
        for (uint16_t x = minX; x <= maxX; x++) {
            Point2D p = { x, y };
            // barycentric coordinates
            double u, v, w;
            barycentric((Point2D){ x, y }, a.pos, b.pos, c.pos, &u, &v, &w);

            // colors
            uint8_t rVal = (uint8_t) (u * a.color.r + v * b.color.r + w * c.color.r);
            uint8_t gVal = (uint8_t) (u * a.color.g + v * b.color.g + w * c.color.g);
            uint8_t bVal = (uint8_t) (u * a.color.b + v * b.color.b + w * c.color.b);

            bool edge1tl = is_top_left(a.pos, b.pos, false);
            bool edge2tl = is_top_left(b.pos, c.pos, false);
            bool edge3tl = is_top_left(c.pos, a.pos, false);

            bool insideU = u > 0 || (u == 0 && edge1tl);
            bool insideV = v > 0 || (v == 0 && edge2tl);
            bool insideW = w > 0 || (w == 0 && edge3tl);

            // render if it's completely inside
            if (insideU && insideV && insideW) {
                put_pixel((Pixel){ x, y, rVal, gVal, bVal, 255 }, display);
            }
        }
    }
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

// rendering pipeline
void render(const ObjMesh* mesh, const Transform transform, Display* display) {
    const Mat4 model = model_mat4(transform);
    const Mat4 camera = camera_mat4((Vec3){ 0, 0, 5 }, (Vec3){ 0, 0, 0 }); // constants for now
    const Mat4 projection = perspective_mat(60.0f, (float) RASTERIZER_WIDTH / RASTERIZER_HEIGHT, 0.1f, 100.0f);
    const Mat4 viewport = viewport_mat4(RASTERIZER_WIDTH, RASTERIZER_HEIGHT);

    printf("%zu", mesh->tri_count);
    printf("%zu", mesh->pos_count);

    // 3 fis per triangle
    for (int t = 0; t < mesh->tri_count; t += 3) {
        // grab face indices
        const FaceIndex fi0 = mesh->triangles[t];
        const FaceIndex fi1 = mesh->triangles[t + 1];
        const FaceIndex fi2 = mesh->triangles[t + 2];

        printf("fi0: %d %d %d\n", fi0.v, fi0.vt, fi0.vn);

        // model space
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

        printf("proj0: %f %f %f %f\n", proj0.x, proj0.y, proj0.z, proj0.w);

        // check if any are behind camera
        if (proj0.w <= 0 || proj1.w <= 0 || proj2.w <= 0) {
            continue;
        }

        // 3 vertices
        Vec4 screen0 = mul_mat_with_vec(viewport, perspective_vec(proj0));
        Vec4 screen1 = mul_mat_with_vec(viewport, perspective_vec(proj1));
        Vec4 screen2 = mul_mat_with_vec(viewport, perspective_vec(proj2));

        Pixel p0 = { (uint16_t) roundf(screen0.x), (uint16_t) roundf(screen0.y), 255, 0, 0, 255 };
        Pixel p1 = { (uint16_t) roundf(screen1.x), (uint16_t) roundf(screen1.y), 255, 0, 0, 255 };
        Pixel p2 = { (uint16_t) roundf(screen2.x), (uint16_t) roundf(screen2.y), 255, 0, 0, 255 };

        printf("%d %d\n", p0.pos.x, p0.pos.y);
        render_triangle(p0, p1, p2, display);
    }
}
