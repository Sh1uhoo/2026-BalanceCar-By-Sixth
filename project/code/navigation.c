#include "navigation.h"
#include "zf_driver_flash.h"
#include <math.h>

#define DEG_TO_RAD (3.1415926535897932384626 / 180.0)
#define GRAVITY 9.8f // 重力加速度，单位 m/s^2

extern vec3f Acc_value;  // deg/s 单位
extern vec3f Gyro_value; // g 单位，g取9.8m/s^2


// 迭代函数：更新姿态、速度、位置
void update_pose(NAV_PoseInfo *pose, vec3f gyro, vec3f acc, float dt) {
  float gx = gyro.x * DEG_TO_RAD;
  float gy = gyro.y * DEG_TO_RAD;
  float gz = gyro.z * DEG_TO_RAD;

  int is_falling = 1;

  // 1. 互补滤波
  // 归一化加速度计测量值
  float acc_norm = vec_length(acc);
  if (0.2f < acc_norm && acc_norm < 1.5f) {
    is_falling = 0;
    vec_smul(&acc, 1 / acc_norm);

    vec3f gravity_gyro; // 陀螺仪估计的重力方向
    {
      float w = pose->q.w, x = pose->q.x, y = pose->q.y, z = pose->q.z;
      gravity_gyro.x = 2 * (x * z - w * y);
      gravity_gyro.y = 2 * (y * z + w * x);
      gravity_gyro.z = w * w - x * x - y * y + z * z;
      vec_normalize(&gravity_gyro);
    }

    // 计算误差：加速度计测量值与估计值的叉积（载体坐标系）
    vec3f error, error_dt;
    error = vec_cross(acc, gravity_gyro);
    error_dt = error;

    // 积分误差
    vec_smul(&error_dt, dt);
    vec_add(&pose->error_int, error_dt);
    // 积分限幅(也可以使用模长作为标准)
    pose->error_int = vec_sclamp(pose->error_int, -pose->clamp, pose->clamp);

    // 应用补偿：补偿量 = KP * error + KI * pose->error_int
    gx += pose->kp * error.x + pose->ki * pose->error_int.x;
    gy += pose->kp * error.y + pose->ki * pose->error_int.y;
    gz += pose->kp * error.z + pose->ki * pose->error_int.z;
  }

  // 2. 用补偿后的陀螺仪更新四元数
  // 计算角增量
  float delta_x = gx * dt;
  float delta_y = gy * dt;
  float delta_z = gz * dt;
  float theta =
      sqrtf(delta_x * delta_x + delta_y * delta_y + delta_z * delta_z);

  // 角度增量转四元数
  quatf q_delta;
  if (theta > 1e-10f) {
    float half = theta * 0.5f;
    float sin_half = sinf(half) / theta;
    q_delta.w = cosf(half);
    q_delta.x = delta_x * sin_half;
    q_delta.y = delta_y * sin_half;
    q_delta.z = delta_z * sin_half;
  } else {
    q_delta.w = 1.0f;
    q_delta.x = q_delta.y = q_delta.z = 0.0f;
  }

  // 3. 速度、位置积分
  // 转换单位：g -> m/s^2
  vec3f acc_body;
  acc_body.x = acc.x * GRAVITY;
  acc_body.y = acc.y * GRAVITY;
  acc_body.z = acc.z * GRAVITY;

  // 转换坐标系（使用东北天坐标，虽然没有磁力计校准方向）
  vec3f acc_nav = quat_rotate(pose->q, acc_body);

  // 去除重力影响
  vec3f a;
  a.x = acc_nav.x;
  a.y = acc_nav.y;
  a.z = acc_nav.z - (is_falling ? 0.0f : GRAVITY);

  vec3f v_new;
  v_new.x = pose->vel.x + a.x * dt;
  v_new.y = pose->vel.y + a.y * dt;
  v_new.z = pose->vel.z + a.z * dt;

  pose->pos.x += (pose->vel.x + v_new.x) * 0.5f * dt;
  pose->pos.y += (pose->vel.y + v_new.y) * 0.5f * dt;
  pose->pos.z += (pose->vel.z + v_new.z) * 0.5f * dt;

  pose->vel = v_new;
}

void NAV_PathInit(NAV_PathRecord *self) { self->current_num = 0; }
void NAV_PathInsert(NAV_PathRecord *self, vec3f new_point) {
  if (self->current_num < MAX_RECORD_POINT) {
    self->points[self->current_num++] = new_point;
  } else {
  }
}
void NAV_PathSqueeze(NAV_PathRecord *self, int k) {
#define MIN(x, y) ((x) < (y) ? (x) : (y))
  if (self->current_num <= 2 || k <= 1)
    return;
  int cur = 1, last = 1;
  for (int lower = 1, upper = MIN(self->current_num, lower + k);
       lower < self->current_num;
       lower += k, upper = MIN(self->current_num, lower + k)) {
    last++;
    for (int l = lower + 1; l < upper; ++l)
      self->points[cur++] = self->points[last++];
  }
  self->current_num -= last - cur;
#undef MIN
}
void NAV_SavePath(NAV_PathRecord *self) {
  // 126-127扇区被占用，使用122-125扇区，最大16KB=>4K个float/i32
  // 每页85个点
  int num = self->current_num;
  int i, sector, page;
  for (i = 0; i < num / 85; ++i) {
    flash_buffer_clear();
    flash_union_buffer[255].int32_type = num;
    for (int j = 0; j < 85; ++j) {
      flash_union_buffer[j * 3 + 0].float_type = self->points[i * 85 + j].x;
      flash_union_buffer[j * 3 + 1].float_type = self->points[i * 85 + j].y;
      flash_union_buffer[j * 3 + 2].float_type = self->points[i * 85 + j].z;
    }
    sector = 122 + i / 4, page = i % 4;
    if (sector > 125)
      return;
    flash_write_page_from_buffer(sector, page);
  }
  flash_buffer_clear();
  flash_union_buffer[255].int32_type = num;
  for (int j = 0; j < num % 85; ++j) {
    flash_union_buffer[j * 3 + 0].float_type = self->points[i * 85 + j].x;
    flash_union_buffer[j * 3 + 1].float_type = self->points[i * 85 + j].y;
    flash_union_buffer[j * 3 + 2].float_type = self->points[i * 85 + j].z;
  }
  sector = 122 + i / 4, page = i % 4;
  if (sector > 125)
    return;
  flash_write_page_from_buffer(sector, page);
}
void NAV_LoadPath(NAV_PathRecord *self) {
  flash_read_page_to_buffer(122, 0);
  uint32_t num = flash_union_buffer[255].uint32_type;
  if (num == 0xffffffff) {
    self->current_num = 0;
  } else {
    self->current_num = num;
    int i, sector, page;
    for (i = 0; i < self->current_num / 85; ++i) {
      sector = 122 + i / 4, page = i % 4;
      flash_read_page_to_buffer(sector, page);
      for (int j = 0; j < 85; ++j) {
        self->points[i * 85 + j].x = flash_union_buffer[j * 3 + 0].float_type;
        self->points[i * 85 + j].y = flash_union_buffer[j * 3 + 1].float_type;
        self->points[i * 85 + j].z = flash_union_buffer[j * 3 + 2].float_type;
      }
    }
    sector = 122 + i / 4, page = i % 4;
    flash_read_page_to_buffer(sector, page);
    for (int j = 0; j < self->current_num % 85; ++j) {
      self->points[i * 85 + j].x = flash_union_buffer[j * 3 + 0].float_type;
      self->points[i * 85 + j].y = flash_union_buffer[j * 3 + 1].float_type;
      self->points[i * 85 + j].z = flash_union_buffer[j * 3 + 2].float_type;
    }
  }
}
