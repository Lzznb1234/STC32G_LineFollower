#ifndef __PID_H__
#define __PID_H__

typedef struct {
    int16_t kp;         // 比例增益 ×100
    int16_t ki;         // 积分增益 ×100
    int16_t kd;         // 微分增益 ×100
    int16_t setpoint;   // 目标值（循迹固定为 0）
    int32_t integral;   // 积分累加
    int16_t last_error; // 上次偏差
    int16_t output;     // PID 输出
} PID_t;

void    PID_Init(PID_t *pid, int16_t kp, int16_t ki, int16_t kd);
int16_t PID_Calc(PID_t *pid, int16_t error);
void    PID_Reset(PID_t *pid);

#endif
