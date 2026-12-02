#pragma once

#include <stdint.h>
#include "types.h"

// 2D dot

int64_t edge_function(Point2D a, Point2D b, Point2D c);
void barycentric(Point2D p, Point2D a, Point2D b, Point2D c, double* u, double* v, double* w);
bool is_top_left(Point2D a, Point2D b, bool clockwise);

// vectors

Vec3 sub_vec3(Vec3 vec1, Vec3 vec2);
float dot_vec3(Vec3 vec1, Vec3 vec2);
Vec3 cross_vec3(Vec3 vec1,  Vec3 vec2);
Vec4 perspective_vec(Vec4 vec1, double inv_w);
float len_vec3(Vec3 vec1);
Vec3 normalize_vec3(Vec3 vec1);

// matricies

Mat4 identity();
Mat4 mul_mat(Mat4 mat1, Mat4 mat2);
Vec4 mul_mat_with_vec(Mat4 mat1, Vec4 vec1);
Mat4 scale_mat(float sx, float sy, float sz, float sw);
Mat4 rotate_x(double angle);
Mat4 rotate_y(double angle);
Mat4 rotate_z(double angle);
Mat4 transpose(Mat4 mat1);
Mat4 translate(Vec3 t);

// camera and projection

Mat4 look_at(Vec3 from, Vec3 to, Vec3 arbitrary_up);
Mat4 perspective_mat(float fov, float aspect, float near, float far);
