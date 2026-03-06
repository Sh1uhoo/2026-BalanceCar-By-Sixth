#include "zf_common_headfile.h"
#include "Control.h"
#include "menu_data.h"
#include "MPU6050.h"
#include "Motor.h"
#include "complementary_filter.h"

float s1, s2, ave_spd, dif_spd; // 平衡环的电机数据
float ave_spd2;
float angle_target = 0.0f; // 平衡环的角度目标
float ave_out = 0.0f; // 平衡环中间速度输出
float dif_out = 0.0f; // 平衡环差速设定

float vel_target = 0.0f; // 速度环的速度目标
float dir_target; // 方向环的方向目标
int fall = 0;
ComplementaryFilter_t imu;

void Control_Bal(void) {
    MPU6050_GetData();
    imu = CF_Update();          // 获取融合后的姿态
    static float err_int = 0.0f, err0 = 0.0f, err1 = 0.0f;
    float target, actual, derr;
    float pa, pb;

    // 读取编码器数据
    s1 = Motor_Get(0);
    s2 = Motor_Get(1);
    ave_spd = (s1 + s2) / 2;
		ave_spd2 = ave_spd2 * 0.85f + ave_spd * 0.15f;
    dif_spd = s1 - s2;

    err1 = err0;
    err0 = angle_target - imu.roll;
    err_int += err0;

    // 积分限幅
    if (err_int > 1000.0f) err_int = 1000.0f;
    if (err_int < -1000.0f) err_int = -1000.0f;

    derr = err0 - err1;

    float kp = (float)bal_pid_data.kp / 10.0f;
    float ki = (float)bal_pid_data.ki / 10.0f;
    float kd = (float)bal_pid_data.kd / 10.0f;

    float ave_out = kp * err0 + ki * err_int + kd * derr;

    pa = ave_out + dif_out;
    pb = ave_out - dif_out;
		
		// 死区补偿
		if (pa >= 0.0f) pa = 400.0f + pa * (10000.0f / 400.0f - 1);
		else pa = -400.0f + pa *(10000.0f / 400.0f - 1);
		if (pb >= 0.0f) pb = 400.0f + pb * (10000.0f / 400.0f - 1);
		else pb = -400.0f + pb *(10000.0f / 400.0f - 1);
		
    // 输出限幅
    if (pa > 10000.0f) pa = 10000.0f;
    if (pb > 10000.0f) pb = 10000.0f;
    if (pa < -10000.0f) pa = -10000.0f;
    if (pb < -10000.0f) pb = -10000.0f;

    // 倾角保护
    if (imu.roll > -50.0f && imu.roll < 50.0f && !fall) {
        Motor_Setspeed(pa, 0);
        Motor_Setspeed(pb, 1);
    } else {
        system_delay_ms(20);
        Motor_Setspeed(0, 0);
        Motor_Setspeed(0, 1);
        fall = 1;
    }
}

void Control_Vel(void)
{
    static float err_int = 0.0f, err0 = 0.0f, err1 = 0.0f;
    float actual, derr;
	
    err1 = err0;
    err0 = vel_target - ave_spd2;
    err_int += err0;

    // 积分限幅
    if (err_int > 1000.0f) err_int = 1000.0f;
    if (err_int < -1000.0f) err_int = -1000.0f;

    derr = err0 - err1;

    float kp = (float)vel_pid_data.kp;
    float ki = (float)vel_pid_data.ki / 10.0f;
    float kd = (float)vel_pid_data.kd / 10.0f;

    angle_target = (kp * err0 + ki * err_int + kd * derr) * -0.0003f;
		
		printf("%f,%f,%f,%f\n", angle_target, imu.roll, vel_target, ave_spd2);
}

void Control_Dir(void)
{
    static float err_int = 0.0f, err0 = 0.0f, err1 = 0.0f;
    float actual, derr;

    err1 = err0;
    err0 = dir_target - dif_spd;
    err_int += err0;

    derr = err0 - err1;

    float kp = (float)dir_pid_data.kp / 10.0f;
    float ki = (float)dir_pid_data.ki / 10.0f;
    float kd = (float)dir_pid_data.kd / 10.0f;

    dif_out = kp * err0 + ki * err_int + kd * derr;
}

void Control_Target(int x, int y)
{
    vel_target = x;
    dir_target = y;
}