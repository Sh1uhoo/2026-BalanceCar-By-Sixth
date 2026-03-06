#include "complementary_filter.h"
#include "zf_common_headfile.h"
#include <stddef.h>

// acc结构体
typedef struct {
  float AX;
	float AY;
	float AZ;
}acc_xyz_value;

// gyro结构体
typedef struct {
  float GX;
	float GY;
	float GZ;
}gyro_xyz_value;

extern acc_xyz_value Acc_value;
extern gyro_xyz_value Gyro_value;

// 互补滤波器
ComplementaryFilter_t cf_filter;
float roll, pitch, yaw;                    // 融合后的欧拉角（使用float保持精度）
const float CF_ALPHA = 0.1f;              // 加速度计权重
const float CF_DT = 0.01f;                // 采样周期（秒），5ms

// 静态函数声明
static float CF_AngleDiff(float a, float b);

void CF_Init() {
    float acc_roll, acc_pitch;

  	float ax = Acc_value.AX, ay = Acc_value.AY, az = Acc_value.AZ;
    CF_GetAccAngle(ax, ay, az, &acc_roll, &acc_pitch);
    
    cf_filter.roll  = acc_roll;
    cf_filter.pitch = acc_pitch;
    cf_filter.yaw   = 0.0f;                // 航向角无绝对参考，初始为0
    cf_filter.alpha = CF_ALPHA;
    cf_filter.dt    = CF_DT;
}

void CF_GetAccAngle(float ax, float ay, float az, 
                    float *roll, float *pitch)
{
    if (roll == NULL || pitch == NULL) 
        return;
    
    float acc_magnitude = sqrtf(ax*ax + ay*ay + az*az);
    if (acc_magnitude < 0.1f) {
        *roll = 0.0f;
        *pitch = 0.0f;
        return;
    }
    
    ax /= acc_magnitude;
    ay /= acc_magnitude;
    az /= acc_magnitude;
		
    *roll = atan2f(ay, az) * 180.0f / PI;
    // 计算俯仰角 (绕Y轴)
    *pitch = atan2f(-ax, sqrtf(ay*ay + az*az)) * 180.0f / PI;

    *roll = CF_NormalizeAngle(*roll);
    *pitch = CF_NormalizeAngle(*pitch);
}
float CF_NormalizeAngle(float angle)
{
    while (angle >= 180.0f) angle -= 360.0f;
    while (angle < -180.0f) angle += 360.0f;
    return angle;
}
static float CF_AngleDiff(float a, float b)
{
    float diff = a - b;
    while (diff > 180.0f) diff -= 360.0f;
    while (diff <= -180.0f) diff += 360.0f;
    return diff;
}

ComplementaryFilter_t CF_Update()
{
    float acc_roll, acc_pitch;
    CF_GetAccAngle(Acc_value.AX, Acc_value.AY, Acc_value.AZ, &acc_roll, &acc_pitch);
    
    float delta_roll  = Gyro_value.GX * cf_filter.dt;
    float delta_pitch = Gyro_value.GY * cf_filter.dt;
    float delta_yaw   = Gyro_value.GZ * cf_filter.dt;
    
  	float gyro_roll  = cf_filter.roll + delta_roll;
    float gyro_pitch = cf_filter.pitch + delta_pitch;
    float gyro_yaw   = cf_filter.yaw + delta_yaw;
    
    gyro_roll  = CF_NormalizeAngle(gyro_roll);
    gyro_pitch = CF_NormalizeAngle(gyro_pitch);
    gyro_yaw   = CF_NormalizeAngle(gyro_yaw);
    
    float error_roll  = CF_AngleDiff(acc_roll, gyro_roll);
    float error_pitch = CF_AngleDiff(acc_pitch, gyro_pitch);
    
    const float MAX_ERROR = 45.0f;
    if (error_roll > MAX_ERROR)  error_roll = MAX_ERROR;
    if (error_roll < -MAX_ERROR) error_roll = -MAX_ERROR;
    if (error_pitch > MAX_ERROR)  error_pitch = MAX_ERROR;
    if (error_pitch < -MAX_ERROR) error_pitch = -MAX_ERROR;
    
    cf_filter.roll  = gyro_roll  + cf_filter.alpha * error_roll;
    cf_filter.pitch = gyro_pitch + cf_filter.alpha * error_pitch;
    cf_filter.yaw   = gyro_yaw;
    
    cf_filter.roll  = CF_NormalizeAngle(cf_filter.roll);
    cf_filter.pitch = CF_NormalizeAngle(cf_filter.pitch);
    cf_filter.yaw   = CF_NormalizeAngle(cf_filter.yaw);
		
		//printf("%f,%f,%f,%f,%f\n", cf_filter.roll, acc_roll,Acc_value.AX, Acc_value.AY, Acc_value.AZ);
    return cf_filter;
}