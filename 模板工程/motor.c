#include "config.h"
#include "motor.h"
void Motor_Init(void)
{
    // --- PWMA 引脚: P1.0 (CH1P), P5.4 (CH2P) 推挽输出 ---
    P1M0 |= 0x01; P1M1 &= ~0x01;   // P1.0 推挽
    P5M0 |= 0x10; P5M1 &= ~0x10;   // P5.4 推挽
    // C2PS 默认 00 → CH2P=P5.4, 无需额外设置

    // --- TB6612 控制引脚: P2.0~P2.3, P2.5 推挽输出 ---
    P2M0 |= 0x2F;   // P2.0~P2.3 + P2.5
    P2M1 &= ~0x2F;

    L_IN1 = 0; L_IN2 = 0;
    R_IN1 = 0; R_IN2 = 0;
    STBY = 1;                       // 使能 TB6612

    // --- PWMA 时基 ---
    PWMA_PSCRH = (PWM_PSC >> 8) & 0xFF;
    PWMA_PSCRL = PWM_PSC & 0xFF;
    PWMA_ARRH  = (PWM_ARR >> 8) & 0xFF;
    PWMA_ARRL  = PWM_ARR & 0xFF;    // ARR=1199 → 20kHz

    // --- PWMA CH1 (P1.0) ---
    PWMA_CCER1 &= ~0x01;
    PWMA_CCMR1 = 0x60;              // PWM 输出模式1
    PWMA_CCER1 |= 0x01;

    // --- PWMA CH2 (P1.2) ---
    PWMA_CCER1 &= ~0x10;
    PWMA_CCMR2 = 0x60;
    PWMA_CCER1 |= 0x10;

    // --- 初始占空比 0 ---
    PWMA_CCR1H = 0; PWMA_CCR1L = 0;
    PWMA_CCR2H = 0; PWMA_CCR2L = 0;

    // --- 使能 PWM 输出 ---
    PWMA_ENO = 0x05;                // ENO1P + ENO2P
    PWMA_BKR = 0x80;
    PWMA_CR1 |= 0x01;
}

void Motor_SetSpeed(int16_t L, int16_t R)
{
    uint16_t duty;
    int16_t  speed;

    STBY = 1;                       // 确保驱动使能

    // ===== 左电机 =====
    speed = L;
    if (speed > 0) {
        speed += DEAD_ZONE;
        if (speed > SPEED_MAX) speed = SPEED_MAX;
    } else if (speed < 0) {
        speed -= DEAD_ZONE;
        if (speed < SPEED_MIN) speed = SPEED_MIN;
    }

    if (speed > 0) {
        duty = (uint16_t)(((uint32_t)speed * PWM_ARR) / SPEED_MAX);
        L_IN1 = 1; L_IN2 = 0;
    } else if (speed < 0) {
        duty = (uint16_t)(((uint32_t)(-speed) * PWM_ARR) / SPEED_MAX);
        L_IN1 = 0; L_IN2 = 1;
    } else {
        duty = 0;
        L_IN1 = 0; L_IN2 = 0;
    }

    PWMA_CCR1H = (duty >> 8) & 0xFF;
    PWMA_CCR1L = duty & 0xFF;

    // ===== 右电机 =====
    speed = R;
    if (speed > 0) {
        speed += DEAD_ZONE;
        if (speed > SPEED_MAX) speed = SPEED_MAX;
    } else if (speed < 0) {
        speed -= DEAD_ZONE;
        if (speed < SPEED_MIN) speed = SPEED_MIN;
    }

    if (speed > 0) {
        duty = (uint16_t)(((uint32_t)speed * PWM_ARR) / SPEED_MAX);
        R_IN1 = 1; R_IN2 = 0;
    } else if (speed < 0) {
        duty = (uint16_t)(((uint32_t)(-speed) * PWM_ARR) / SPEED_MAX);
        R_IN1 = 0; R_IN2 = 1;
    } else {
        duty = 0;
        R_IN1 = 0; R_IN2 = 0;
    }

    PWMA_CCR2H = (duty >> 8) & 0xFF;
    PWMA_CCR2L = duty & 0xFF;
}

void Motor_Brake(void)
{
    STBY = 0;                       // 断开驱动, 电机自由滑行
    L_IN1 = 0; L_IN2 = 0;
    R_IN1 = 0; R_IN2 = 0;
    PWMA_CCR1H = 0; PWMA_CCR1L = 0;
    PWMA_CCR2H = 0; PWMA_CCR2L = 0;
}
