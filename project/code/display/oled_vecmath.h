#ifndef DISPLAY_VECMATH_H
#define DISPLAY_VECMATH_H

typedef struct {
  int x, y;
} vec2i;
typedef struct {
  float x, y;
} vec2f;
typedef struct {
  float x, y, z;
} vec3f;

typedef struct {
  float w, x, y, z;
} quatf;

float vec_dot(vec3f a, vec3f b);
vec3f vec_cross(vec3f a, vec3f b);
float vec_length(vec3f v);
void vec_normalize(vec3f *v);
void vec_smul(vec3f *v, float k);
void vec_add(vec3f *v, vec3f w);
vec3f vec_sclamp(vec3f v, float m, float M);
quatf quat_multiply(quatf q1, quatf q2);
vec3f quat_rotate(quatf q, vec3f v);
void quat_normalize(quatf *q);
void quat_conj(quatf *q);

#endif // !DISPLAY_VECMATH_H
