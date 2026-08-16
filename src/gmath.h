#pragma once

#include <stdint.h>
#include "types.h"

// 2D dot

int64_t edge_function(Point2D a, Point2D b, Point2D c);
void barycentric(Point2D p, Point2D a, Point2D b, Point2D c, double* u, double* v, double* w);
bool is_top_left(Point2D a, Point2D b, bool clockwise);

// vectors

Vec2 add_vec2(Vec2 vec1, Vec2 vec2);
Vec3 add_vec3(Vec3 vec1, Vec3 vec2);
Vec4 add_vec4(Vec4 vec1, Vec4 vec2);
Vec2 sub_vec2(Vec2 vec1, Vec2 vec2);
Vec3 sub_vec3(Vec3 vec1, Vec3 vec2);
Vec4 sub_vec4(Vec4 vec1, Vec4 vec2);
Vec2 scale_vec2(Vec2 vec1, float s);
Vec3 scale_vec3(Vec3 vec1, float s);
Vec4 scale_vec4(Vec4 vec1, float s);
Vec2 mul_vec2(Vec2 vec1, Vec2 vec2);
Vec3 mul_vec3(Vec3 vec1, Vec3 vec2);
Vec4 mul_vec4(Vec4 vec1, Vec4 vec2);
float dot_vec2(Vec2 vec1, Vec2 vec2);
float dot_vec3(Vec3 vec1, Vec3 vec2);
Vec3 cross_vec3(Vec3 vec1,  Vec3 vec2);
Vec4 perspective_vec(Vec4 vec1);
float len_vec2(Vec2 vec1);
float len_vec3(Vec3 vec1);
float len_vec4(Vec4 vec1);
float sqlen_vec2(Vec2 vec1);
float sqlen_vec3(Vec3 vec1);
float sqlen_vec4(Vec4 vec1);
Vec2 normalize_vec2(Vec2 vec1);
Vec3 normalize_vec3(Vec3 vec1);
Vec4 normalize_vec4(Vec4 vec1);
float lerp(float a, float b, float t);
Vec2 lerp_vec2(Vec2 vec1, Vec2 vec2, float t);
Vec3 lerp_vec3(Vec3 vec1, Vec3 vec2, float t);
Vec4 lerp_vec4(Vec4 vec1, Vec4 vec2, float t);
Vec2 neg_vec2(Vec2 vec1);
Vec3 neg_vec3(Vec3 vec1);
Vec4 neg_vec4(Vec4 vec1);

// matricies

Mat3 identity_mat3();
Mat4 identity();
Mat4 mul_mat(Mat4 mat1, Mat4 mat2);
Vec4 mul_mat_with_vec(Mat4 mat1, Vec4 vec1);
Mat4 scale_mat(float sx, float sy, float sz, float sw);
Mat4 rotate_x(double angle);
Mat4 rotate_y(double angle);
Mat4 rotate_z(double angle);
Mat4 transpose(Mat4 mat1);
Mat4 mat4_inverse(Mat4 mat1, int* ok);
Mat4 translate(Vec3 t);

// camera and projection

Mat4 look_at(Vec3 from, Vec3 to, Vec3 arbitrary_up);
Mat4 perspective_mat(float fov, float aspect, float near, float far);
