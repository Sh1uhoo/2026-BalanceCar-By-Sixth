#include "display/oled_vecmath.h"
#include <math.h>

// 向量点积
float vec_dot(vec3f a, vec3f b) { return a.x * b.x + a.y * b.y + a.z * b.z; }

// 向量叉积
vec3f vec_cross(vec3f a, vec3f b) {
  vec3f result;
  result.x = a.y * b.z - a.z * b.y;
  result.y = a.z * b.x - a.x * b.z;
  result.z = a.x * b.y - a.y * b.x;
  return result;
}

// 向量长度（模）
float vec_length(vec3f v) { return sqrtf(v.x * v.x + v.y * v.y + v.z * v.z); }
void vec_normalize(vec3f *v) {
  float len_inv = 1 / vec_length(*v);
  v->x *= len_inv;
  v->y *= len_inv;
  v->z *= len_inv;
}
void vec_smul(vec3f *v, float k) {
  v->x *= k;
  v->y *= k;
  v->z *= k;
}
void vec_add(vec3f *v, vec3f w) {
  v->x += w.x;
  v->y += w.y;
  v->z += w.z;
}
vec3f vec_sclamp(vec3f v, float m, float M) {
  if (v.x < m)
    v.x = m;
  if (v.x > M)
    v.x = M;
  if (v.y < m)
    v.y = m;
  if (v.y > M)
    v.y = M;
  if (v.z < m)
    v.z = m;
  if (v.z > M)
    v.z = M;
  return v;
}

// 四元数乘法：res = q1 * q2
quatf quat_multiply(quatf q1, quatf q2) {
  quatf res;
  res.w = q1.w * q2.w - q1.x * q2.x - q1.y * q2.y - q1.z * q2.z;
  res.x = q1.w * q2.x + q1.x * q2.w + q1.y * q2.z - q1.z * q2.y;
  res.y = q1.w * q2.y - q1.x * q2.z + q1.y * q2.w + q1.z * q2.x;
  res.z = q1.w * q2.z + q1.x * q2.y - q1.y * q2.x + q1.z * q2.w;
  return res;
}

// 用四元数旋转向量：v_out = q * v * q_conj
vec3f quat_rotate(quatf q, vec3f v) {
  float x = q.x, y = q.y, z = q.z, w = q.w;
  float vx = v.x, vy = v.y, vz = v.z;
  // 直接使用旋转矩阵公式
  float xx = x * x, yy = y * y, zz = z * z;
  float xy = x * y, xz = x * z, yz = y * z;
  float wx = w * x, wy = w * y, wz = w * z;

  vec3f res;
  res.x = vx * (1 - 2 * (yy + zz)) + vy * 2 * (xy - wz) + vz * 2 * (xz + wy);
  res.y = vx * 2 * (xy + wz) + vy * (1 - 2 * (xx + zz)) + vz * 2 * (yz - wx);
  res.z = vx * 2 * (xz - wy) + vy * 2 * (yz + wx) + vz * (1 - 2 * (xx + yy));
  return res;
}

// 归一化四元数
void quat_normalize(quatf *q) {
  float norm = sqrtf(q->w * q->w + q->x * q->x + q->y * q->y + q->z * q->z);
  if (norm > 1e-6f) {
    q->w /= norm;
    q->x /= norm;
    q->y /= norm;
    q->z /= norm;
  }
}

// 取四元数共轭
void quat_conj(quatf *q) {
  q->x = -q->x;
  q->y = -q->y;
  q->z = -q->z;
}
