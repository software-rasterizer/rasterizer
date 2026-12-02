#include "gmath.h"

#include <math.h>
#include <stdio.h>

// calculates whether c is on right or left of a <-> b
// left -> c > 0; right -> c < 0; on line -> c = 0
// the result of this is 2 * area
int64_t edge_function(const Point2D a, const Point2D b, const Point2D c) {
    const int64_t bax = (int64_t)b.x - a.x;
    const int64_t bay = (int64_t)b.y - a.y;
    const int64_t cax = (int64_t)c.x - a.x;
    const int64_t cay = (int64_t)c.y - a.y;

    return bax * cay - bay * cax;
}

// calculate barycentric coordinates based on
void barycentric(const Point2D p, const Point2D a, const Point2D b, const Point2D c, double* u, double* v, double* w) {
    const int64_t area_abc = edge_function(a, b, c);
    const int64_t area_pbc = edge_function(p, b, c);
    const int64_t area_pca = edge_function(p, c, a);
    const int64_t area_pab = edge_function(p, a, b);

    const double inv_area_abc = 1.0 / (double) area_abc;

    *u = (double) area_pbc * inv_area_abc;
    *v = (double) area_pca * inv_area_abc;
    *w = (double) area_pab * inv_area_abc;
}

bool is_top_left(const Point2D a, const Point2D b, const bool clockwise) {
    const bool isTopEdge = a.y == b.y && (clockwise ? b.x > a.x : b.x < a.x); // same y, b right of a
    const bool isLeftEdge = clockwise ? b.y < a.y : b.y > a.y;

    return isTopEdge || isLeftEdge;
};


/*
 * vector functions
*/

Vec3 sub_vec3(const Vec3 vec1, const Vec3 vec2) {
    return (Vec3){
        .x = vec1.x - vec2.x,
        .y = vec1.y - vec2.y,
        .z = vec1.z - vec2.z
    };
}

float dot_vec3(const Vec3 vec1, const Vec3 vec2) {
    return vec1.x * vec2.x + vec1.y * vec2.y + vec1.z * vec2.z;
}

Vec3 cross_vec3(const Vec3 vec1, const Vec3 vec2) {
    const float a1 = vec1.x, a2 = vec1.y, a3 = vec1.z;
    const float b1 = vec2.x, b2 = vec2.y, b3 = vec2.z;

    return (Vec3){
        .x = a2 * b3 - a3 * b2,
        .y = a3 * b1 - a1 * b3,
        .z = a1 * b2 - a2 * b1
    };
}

Vec4 perspective_vec(const Vec4 vec1, const double inv_w) {
    if (fabsf(vec1.w) < 0.0001) {
        return vec1; // w is too low
    }

    return (Vec4){
        .x = vec1.x * inv_w,
        .y = vec1.y * inv_w,
        .z = vec1.z * inv_w,
        .w = 1
    };
}

float len_vec3(const Vec3 vec1) {
    return sqrtf(vec1.x * vec1.x + vec1.y * vec1.y + vec1.z * vec1.z);
}

Vec3 normalize_vec3(const Vec3 vec1) {
    const float length = len_vec3(vec1);

    if (length < 0.0001) {
        fprintf(stderr, "Vector with length zero. Skipping.");
        return vec1;
    }

    return (Vec3){
        .x = vec1.x / length,
        .y = vec1.y / length,
        .z = vec1.z / length
    };
}

/*
 * matrix functions
 */

Mat4 identity() {
    Mat4 m = { 0 };
    m.m[0][0] = m.m[1][1] = m.m[2][2] = m.m[3][3] = 1.0f;
    return m;
}

Mat4 mul_mat(const Mat4 mat1, const Mat4 mat2) {
    Mat4 m = { 0 };

    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 4; j++) {
            float sum = 0.0f;

            for (int k = 0; k < 4; k++) {
                sum += mat1.m[i][k] * mat2.m[k][j];
            }
            m.m[i][j] = sum;
        }
    }

    return m;
}

Vec4 mul_mat_with_vec(const Mat4 mat1, const Vec4 vec1) {
    Vec4 v = { 0 };

    v.x = vec1.x * mat1.m[0][0] + vec1.y * mat1.m[1][0] + vec1.z * mat1.m[2][0] + vec1.w * mat1.m[3][0];
    v.y = vec1.x * mat1.m[0][1] + vec1.y * mat1.m[1][1] + vec1.z * mat1.m[2][1] + vec1.w * mat1.m[3][1];
    v.z = vec1.x * mat1.m[0][2] + vec1.y * mat1.m[1][2] + vec1.z * mat1.m[2][2] + vec1.w * mat1.m[3][2];
    v.w = vec1.x * mat1.m[0][3] + vec1.y * mat1.m[1][3] + vec1.z * mat1.m[2][3] + vec1.w * mat1.m[3][3];

    return v;
}

Mat4 scale_mat(const float sx, const float sy, const float sz, const float sw) {
    Mat4 scale_mat = identity();
    scale_mat.m[0][0] = sx;
    scale_mat.m[1][1] = sy;
    scale_mat.m[2][2] = sz;
    scale_mat.m[3][3] = sw;

    return scale_mat;
}

// rot over x-axis, angle in rads
Mat4 rotate_x(const double angle) {
    const float c = (float) cos(angle);
    const float s = (float) sin(angle);

    Mat4 m = identity();
    m.m[1][1] = c;
    m.m[1][2] = s;
    m.m[2][1] = -s;
    m.m[2][2] = c;
    return m;
}

// rot over y-axis, angle in rads
Mat4 rotate_y(const double angle) {
    const float c = (float) cos(angle);
    const float s = (float) sin(angle);

    Mat4 m = identity();
    m.m[0][0] = c;
    m.m[0][2] = -s;
    m.m[2][0] = s;
    m.m[2][2] = c;
    return m;
}

// rotate over z-axis, angle in rads
Mat4 rotate_z(const double angle) {
    const float c = (float) cos(angle);
    const float s = (float) sin(angle);

    Mat4 m = identity();
    m.m[0][0] = c;
    m.m[0][1] = s;
    m.m[1][0] = -s;
    m.m[1][1] = c;

    return m;
}

// flip over diagonal
Mat4 transpose(const Mat4 mat1) {
    Mat4 transp_mat = { 0 };
    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 4; j++) {
            transp_mat.m[i][j] = mat1.m[j][i];
        }
    }

    return transp_mat;
}

Mat4 translate(const Vec3 t) {
    Mat4 m = identity();
    m.m[3][0] = t.x;
    m.m[3][1] = t.y;
    m.m[3][2] = t.z;
    return m;
}

/*
 * camera and projection
*/


// camera-to-world, builds view matrix
Mat4 look_at(const Vec3 from, const Vec3 to, const Vec3 arbitrary_up) {
    const Vec3 forward = normalize_vec3(sub_vec3(from, to));
    const Vec3 right = normalize_vec3(cross_vec3(arbitrary_up, forward)); // arbitrary up defines which way is up, direction does not matter
    const Vec3 up = cross_vec3(forward, right); // calculate actual up, rather than arbitrary

    Mat4 m = identity();
    m.m[0][0] = right.x, m.m[1][0] = right.y, m.m[2][0] = right.z;
    m.m[0][1] = up.x, m.m[1][1] = up.y, m.m[2][1] = up.z;
    m.m[0][2] = forward.x, m.m[1][2] = forward.y, m.m[2][2] = forward.z;

    // translate
    m.m[3][0] = -dot_vec3(right, from);
    m.m[3][1] = -dot_vec3(up, from);
    m.m[3][2] = -dot_vec3(forward, from);

    return m;
}

// fov in rads
Mat4 perspective_mat(const float fov, const float aspect, const float near, const float far) {
    Mat4 m = identity();

    const float tan_fov = tanf(fov * 0.5f);

    m.m[0][0] = 1 / tan_fov / aspect;
    m.m[1][1] = 1.0f / tan_fov;
    m.m[2][2] = -(far + near) / (far - near);
    m.m[3][2] = -(2.0f * far * near) / (far - near);
    m.m[2][3] = -1.0f;
    m.m[3][3] = 0.0f;

    return m;
}
