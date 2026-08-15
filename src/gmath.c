#include "gmath.h"

#include <math.h>
#include <stdio.h>

// calculates whether c is on right or left of a <-> b
// left -> c > 0; right -> c < 0; on line -> c = 0
// the result of this is 2 * area
int64_t edge_function(const Point2D a, const Point2D b, const Point2D c) {
    const int32_t bax = b.x - a.x;
    const int32_t bay = b.y - a.y;
    const int32_t cax = c.x - a.x;
    const int32_t cay = c.y - a.y;

    return bax * cay - bay * cax;
}

// calculate barycentric coordinates based on
void barycentric(const Point2D p, const Point2D a, const Point2D b, const Point2D c, double* u, double* v, double* w) {
    const int64_t area_abc = edge_function(a, b, c);
    const int64_t area_pbc = edge_function(p, b, c);
    const int64_t area_pca = edge_function(p, c, a);
    const int64_t area_pab = edge_function(p, a, b);

    const double inverse_area = 1 / (double) area_abc;
    *u = (double) area_pbc * inverse_area;
    *v = (double) area_pca * inverse_area;
    *w = (double) area_pab * inverse_area;
}

bool is_top_left(const Point2D a, const Point2D b, const bool clockwise) {
    const bool isTopEdge = a.y == b.y && clockwise ? b.x > a.x : b.x < a.x; // same y, b right of a
    const bool isLeftEdge = clockwise ? b.y > a.y : b.y < a.y;

    return isTopEdge || isLeftEdge;
};


/*
 * vector functions
*/

Vec2 add_vec2(const Vec2 vec1, const Vec2 vec2) {
    Vec2 v = { 0, 0 };
    v.x = vec1.x + vec2.x;
    v.y = vec1.y + vec2.y;
    return v;
}

Vec3 add_vec3(const Vec3 vec1, const Vec3 vec2) {
    Vec3 v = { 0, 0, 0 };
    v.x = vec1.x + vec2.x;
    v.y = vec1.y + vec2.y;
    v.z = vec1.z + vec2.z;
    return v;
}

Vec4 add_vec4(const Vec4 vec1, const Vec4 vec2) {
    Vec4 v = { 0, 0, 0, 0 };
    v.x = vec1.x + vec2.x;
    v.y = vec1.y + vec2.y;
    v.z = vec1.z + vec2.z;
    v.w = vec1.w + vec2.w;
    return v;
}

Vec2 sub_vec2(const Vec2 vec1, const Vec2 vec2) {
    Vec2 v = { 0, 0 };
    v.x = vec1.x - vec2.x;
    v.y = vec1.y - vec2.y;
    return v;
}

Vec3 sub_vec3(const Vec3 vec1, const Vec3 vec2) {
    Vec3 v = { 0, 0, 0 };
    v.x = vec1.x - vec2.x;
    v.y = vec1.y - vec2.y;
    v.z = vec1.z - vec2.z;
    return v;
}

Vec4 sub_vec4(const Vec4 vec1, const Vec4 vec2) {
    Vec4 v = { 0, 0, 0, 0 };
    v.x = vec1.x - vec2.x;
    v.y = vec1.y - vec2.y;
    v.z = vec1.z - vec2.z;
    v.w = vec1.w - vec2.w;
    return v;
}

Vec2 scale_vec2(const Vec2 vec1, const float s) {
    return (Vec2){ vec1.x * s, vec1.y * s };
}

Vec3 scale_vec3(const Vec3 vec1, const float s) {
    return (Vec3){ vec1.x * s, vec1.y * s, vec1.z * s };
}

Vec4 scale_vec4(const Vec4 vec1, const float s) {
    return (Vec4){ vec1.x * s, vec1.y * s, vec1.z * s, vec1.w * s };
}

Vec2 mul_vec2(const Vec2 vec1, const Vec2 vec2) {
    return (Vec2){ vec1.x * vec2.x, vec1.y * vec2.y };
}

Vec3 mul_vec3(const Vec3 vec1, const Vec3 vec2) {
    return (Vec3){ vec1.x * vec2.x, vec1.y * vec2.y, vec1.z * vec2.z };
}

Vec4 mul_vec4(const Vec4 vec1, const Vec4 vec2) {
    return (Vec4){ vec1.x * vec2.x, vec1.y * vec2.y,  vec1.z * vec2.z, vec1.w * vec2.w };
}

float dot_vec2(const Vec2 vec1, const Vec2 vec2) {
    return vec1.x * vec2.x + vec1.y * vec2.y;
}

float dot_vec3(const Vec3 vec1, const Vec3 vec2) {
    return vec1.x * vec2.x + vec1.y * vec2.y + vec1.z * vec2.z;
}

Vec3 cross_vec3(const Vec3 vec1, const Vec3 vec2) {
    const float a1 = vec1.x, a2 = vec1.y, a3 = vec1.z;
    const float b1 = vec2.x, b2 = vec2.y, b3 = vec2.z;

    Vec3 v = { 0 };
    v.x = a2 * b3 - a3 * b2;
    v.y = a3 * b1 - a1 * b3;
    v.z = a1 * b2 - a2 * b1;

    return v;
}

Vec4 perspective_vec(const Vec4 vec1) {
    if (fabsf(vec1.w) < 0.0001) {
        return vec1; // w is too low
    }

    float inv_w = 1 / vec1.w;

    Vec4 v = { 0 };
    v.x = vec1.x * inv_w;
    v.y = vec1.y * inv_w;
    v.z = vec1.z * inv_w;
    v.w = 1;

    return v;
}

float len_vec2(const Vec2 vec1) {
    return sqrtf(vec1.x * vec1.x + vec1.y * vec1.y);
}

float len_vec3(const Vec3 vec1) {
    return sqrtf(vec1.x * vec1.x + vec1.y * vec1.y + vec1.z * vec1.z);
}

float len_vec4(const Vec4 vec1) {
    return sqrtf(vec1.x * vec1.x + vec1.y * vec1.y + vec1.z * vec1.z);
}

float sqlen_vec2(const Vec2 vec1) {
    return vec1.x * vec1.x + vec1.y * vec1.y;
}

float sqlen_vec3(const Vec3 vec1) {
    return vec1.x * vec1.x + vec1.y * vec1.y + vec1.z * vec1.z;
}

float sqlen_vec4(const Vec4 vec1) {
    return vec1.x * vec1.x + vec1.y * vec1.y + vec1.z * vec1.z;
}

Vec2 normalize_vec2(const Vec2 vec1) {
    const float length = len_vec2(vec1);

    if (length < 0.0001) {
        // placeholder value, stops inv_length from becoming inf
        fprintf(stderr, "Vector with length zero. Skipping.");
        return vec1;
    }

    const float inv_length = 1 / length;

    Vec2 v = { 0 };
    v.x = vec1.x * inv_length;
    v.y = vec1.y * inv_length;

    return v;
}

Vec3 normalize_vec3(const Vec3 vec1) {
    const float length = len_vec3(vec1);

    if (length < 0.0001) {
        fprintf(stderr, "Vector with length zero. Skipping.");
        return vec1;
    }

    const float inv_length = 1 / length;

    Vec3 v = { 0 };
    v.x = vec1.x * inv_length;
    v.y = vec1.y * inv_length;
    v.z = vec1.z * inv_length;

    return v;
}

Vec4 normalize_vec4(const Vec4 vec1) {
    const float length = len_vec4(vec1);

    if (length < 0.0001) {
        fprintf(stderr, "Vector with length zero. Skipping.");
        return vec1;
    }

    const float inv_length = 1 / length;

    Vec4 v = { 0 };
    v.x = vec1.x * inv_length;
    v.y = vec1.y * inv_length;
    v.z = vec1.z * inv_length;
    v.w = 1;

    return v;
}

float lerp(const float a, const float b, const float t) {
    return (b - a) * t + a;
}

Vec2 lerp_vec2(const Vec2 vec1, const Vec2 vec2, const float t) {
    Vec2 v = { 0 };
    v.x = lerp(vec1.x, vec2.x, t);
    v.y = lerp(vec1.y, vec2.y, t);
    return v;
}

Vec3 lerp_vec3(const Vec3 vec1, const Vec3 vec2, const float t) {
    Vec3 v = { 0 };
    v.x = lerp(vec1.x, vec2.x, t);
    v.y = lerp(vec1.y, vec2.y, t);
    v.z = lerp(vec1.z, vec2.z, t);
    return v;
}

Vec4 lerp_vec4(const Vec4 vec1, const Vec4 vec2, const float t) {
    Vec4 v = { 0 };
    v.x = lerp(vec1.x, vec2.x, t);
    v.y = lerp(vec1.y, vec2.y, t);
    v.z = lerp(vec1.z, vec2.z, t);
    v.w = lerp(vec1.w, vec2.w, t);
    return v;
}

Vec2 neg_vec2(const Vec2 vec1) {
    return scale_vec2(vec1, -1);
}

Vec3 neg_vec3(const Vec3 vec1) {
    return scale_vec3(vec1, -1);
}

Vec4 neg_vec4(const Vec4 vec1) {
    return scale_vec4(vec1, -1);
}

/*
 * matrix functions
 */

Mat3 identity_mat3() {
    Mat3 m = { 0 };
    m.m[0][0] = m.m[1][1] = m.m[2][2] = 1.0f;
    return m;
}

Mat4 identity() {
    Mat4 m = { 0 };
    m.m[0][0] = m.m[1][1] = m.m[2][2] = m.m[3][3] = 1.0f;
    return m;
}

Mat4 mul_mat(const Mat4 mat1, const Mat4 mat2) {
    Mat4 m = { 0 };

    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 3; j++) {
            m.m[i][j] = mat1.m[i][j] * mat2.m[j][i];
        }
    }

    return m;
}

Mat4 mul_mat_with_vec(const Mat4 mat1, const Vec4 vec1) {
    Mat4 m = { 0 };

    m.m[0][0] = mat1.m[0][0] * vec1.x;
    m.m[0][1] = mat1.m[0][1] * vec1.y;
    m.m[0][2] = mat1.m[0][2] * vec1.z;
    m.m[0][3] = mat1.m[0][3] * vec1.w;

    m.m[1][0] = mat1.m[1][0] * vec1.x;
    m.m[1][1] = mat1.m[1][1] * vec1.y;
    m.m[1][2] = mat1.m[1][2] * vec1.z;
    m.m[1][3] = mat1.m[1][3] * vec1.w;

    m.m[2][0] = mat1.m[2][0] * vec1.x;
    m.m[2][1] = mat1.m[2][1] * vec1.y;
    m.m[2][2] = mat1.m[2][2] * vec1.z;
    m.m[2][3] = mat1.m[2][3] * vec1.w;

    m.m[3][0] = mat1.m[3][0] * vec1.x;
    m.m[3][1] = mat1.m[3][1] * vec1.y;
    m.m[3][2] = mat1.m[3][2] * vec1.z;
    m.m[3][3] = mat1.m[3][3] * vec1.w;

    return m;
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

// cofactor method, used claude to write function given its tedious
Mat4 mat4_inverse(Mat4 mat1, int* ok) {
    // extract from matrix
    const float a00 = mat1.m[0][0], a01 = mat1.m[0][1], a02 = mat1.m[0][2], a03 = mat1.m[0][3];
    const float a10 = mat1.m[1][0], a11 = mat1.m[1][1], a12 = mat1.m[1][2], a13 = mat1.m[1][3];
    const float a20 = mat1.m[2][0], a21 = mat1.m[2][1], a22 = mat1.m[2][2], a23 = mat1.m[2][3];
    const float a30 = mat1.m[3][0], a31 = mat1.m[3][1], a32 = mat1.m[3][2], a33 = mat1.m[3][3];

    // 2x2 sub-determinants
    const float b00 = a00 * a11 - a01 * a10;
    const float b01 = a00 * a12 - a02 * a10;
    const float b02 = a00 * a13 - a03 * a10;
    const float b03 = a01 * a12 - a02 * a11;
    const float b04 = a01 * a13 - a03 * a11;
    const float b05 = a02 * a13 - a03 * a12;
    const float b06 = a20 * a31 - a21 * a30;
    const float b07 = a20 * a32 - a22 * a30;
    const float b08 = a20 * a33 - a23 * a30;
    const float b09 = a21 * a32 - a22 * a31;
    const float b10 = a21 * a33 - a23 * a31;
    const float b11 = a22 * a33 - a23 * a32;

    // calculate determinant
    const float det = b00 * b11 - b01 * b10 + b02 * b09 + b03 * b08 - b04 * b07 + b05 * b06;

    Mat4 result;
    if (fabsf(det) < 1e-8f) {
        if (ok) *ok = 0;
        // fall back to identity
        for (int r = 0; r < 4; r++)
            for (int c = 0; c < 4; c++)
                result.m[r][c] = r == c ? 1.0f : 0.0f;
        return result;
    }

    const float inv_det = 1.0f / det;

    result.m[0][0] = (a11 * b11 - a12 * b10 + a13 * b09) * inv_det;
    result.m[0][1] = (-a01 * b11 + a02 * b10 - a03 * b09) * inv_det;
    result.m[0][2] = (a31 * b05 - a32 * b04 + a33 * b03) * inv_det;
    result.m[0][3] = (-a21 * b05 + a22 * b04 - a23 * b03) * inv_det;

    result.m[1][0] = (-a10 * b11 + a12 * b08 - a13 * b07) * inv_det;
    result.m[1][1] = (a00 * b11 - a02 * b08 + a03 * b07) * inv_det;
    result.m[1][2] = (-a30 * b05 + a32 * b02 - a33 * b01) * inv_det;
    result.m[1][3] = (a20 * b05 - a22 * b02 + a23 * b01) * inv_det;

    result.m[2][0] = (a10 * b10 - a11 * b08 + a13 * b06) * inv_det;
    result.m[2][1] = (-a00 * b10 + a01 * b08 - a03 * b06) * inv_det;
    result.m[2][2] = (a30 * b04 - a31 * b02 + a33 * b00) * inv_det;
    result.m[2][3] = (-a20 * b04 + a21 * b02 - a23 * b00) * inv_det;

    result.m[3][0] = (-a10 * b09 + a11 * b07 - a12 * b06) * inv_det;
    result.m[3][1] = (a00 * b09 - a01 * b07 + a02 * b06) * inv_det;
    result.m[3][2] = (-a30 * b03 + a31 * b01 - a32 * b00) * inv_det;
    result.m[3][3] = (a20 * b03 - a21 * b01 + a22 * b00) * inv_det;

    if (ok) *ok = 1;
    return result;
}

Mat4 translate(const Vec3 t) {
    Mat4 m = identity();
    m.m[0][3] = t.x;
    m.m[1][3] = t.y;
    m.m[2][3] = t.z;
    return m;
}

/*
 * camera and projection
*/


// camera-to-world
Mat4 look_at(const Vec3 from, const Vec3 to, const Vec3 arbitrary_up) {
    const Vec3 forward = normalize_vec3(sub_vec3(from, to));
    const Vec3 right = normalize_vec3(cross_vec3(arbitrary_up, forward));
    const Vec3 up = cross_vec3(forward, right);

    Mat4 m = identity();
    m.m[0][0] = right.x, m.m[0][1] = right.y, m.m[0][2] = right.z;
    m.m[1][0] = up.x, m.m[1][1] = up.y, m.m[1][2] = up.z;
    m.m[2][0] = forward.x, m.m[2][1] = forward.y, m.m[2][2] = forward.z;

    // translate
    m.m[0][3] = -dot_vec3(right, from);
    m.m[1][3] = -dot_vec3(up, from);
    m.m[2][3] = -dot_vec3(forward, from);

    return m;
}

// fov in rads
Mat4 perspective_mat(const float fov, const float aspect, const float near, const float far) {
    Mat4 m = identity();

    float tan_fov = tanf(fov * 0.5f);
    float inv_tan = 1.0f / tan_fov;
    float inv_diff = far - near;
    m.m[0][0] = inv_tan / aspect;
    m.m[1][1] = 1.0f * inv_tan;
    m.m[2][2] = -(far + near) * inv_diff;
    m.m[2][3] = -(2.0f * far * near) * inv_diff;
    m.m[3][2] = -1.0f;
    m.m[3][3] = 0;

    return m;
}
