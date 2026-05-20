#include "config.h"
#include "pid.h"

void PID_Init(PID_t *pid, int16_t kp, int16_t ki, int16_t kd)
{
    pid->kp        = kp;
    pid->ki        = ki;
    pid->kd        = kd;
    pid->setpoint  = 0;
    pid->integral  = 0;
    pid->last_error = 0;
    pid->output    = 0;
}

int16_t PID_Calc(PID_t *pid, int16_t error)
{
    int32_t p_term, d_term, out;

    // 比例项
    p_term = (int32_t)pid->kp * error;

    // 微分项 (KD × 偏差变化量)
    d_term = (int32_t)pid->kd * (error - pid->last_error);

    // 积分项 (循迹暂不使用 KI=0)
    if (pid->ki != 0) {
        pid->integral += error;
        // 积分限幅
        if (pid->integral > PID_INTEG_MAX)  pid->integral = PID_INTEG_MAX;
        if (pid->integral < -PID_INTEG_MAX) pid->integral = -PID_INTEG_MAX;
    }

    // 合成输出 (÷100 因为增益是 ×100 定点数)
    out = (p_term + d_term + pid->ki * pid->integral) / 100;

    // 输出限幅
    if (out > PID_OUT_MAX)  out = PID_OUT_MAX;
    if (out < -PID_OUT_MAX) out = -PID_OUT_MAX;

    pid->last_error = error;
    pid->output = (int16_t)out;

    return pid->output;
}

void PID_Reset(PID_t *pid)
{
    pid->integral   = 0;
    pid->last_error = 0;
    pid->output     = 0;
}
