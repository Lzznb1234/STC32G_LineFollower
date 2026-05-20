#ifndef __CONFIG_H__
#define __CONFIG_H__

#include <STC32G.H>

// ========== 类型定义 ==========
typedef unsigned char  uint8_t;
typedef unsigned int   uint16_t;
typedef unsigned long  uint32_t;
typedef signed   char  int8_t;
typedef signed   int   int16_t;
typedef signed   long  int32_t;

typedef unsigned char  u8;
typedef unsigned int   u16;
typedef unsigned long  u32;
typedef signed   char  s8;
typedef signed   int   s16;
typedef signed   long  s32;

// ========== 系统 ==========
#define MAIN_Fosc       24000000UL

// ========== PWM (PWMA CH1=P1.0, CH2=P5.4) ==========
#define PWM_FREQ        20000
#define PWM_ARR         1199
#define PWM_PSC         0

// ========== 编码器 ==========
#define PULSE_PER_REV   13      // 编码器线数
#define GEAR_RATIO      30      // 减速比
#define LEFT_PPR        (PULSE_PER_REV * GEAR_RATIO * 4)   // 1560 脉冲/轮转
#define RIGHT_PPR       (PULSE_PER_REV * GEAR_RATIO * 1)   // 390 脉冲/轮转
// 左: PWMB CH5(P0.0)=A相, CH6(P0.1)=B相, PWMB_PS=0x0A
// 右: T3(P0.4)=A相, INT0(P3.2)=B相

// ========== 电机速度范围 ==========
#define SPEED_MAX       1000
#define SPEED_MIN      -1000
#define BASE_SPEED      500

// ========== 电机死区 ==========
#define DEAD_ZONE       80

// ========== PID 参数（×100 定点数）==========
#define KP_DEFAULT      40      // 0.40
#define KI_DEFAULT      0       // 0.00
#define KD_DEFAULT      60      // 0.60
#define PID_OUT_MAX     3000
#define PID_INTEG_MAX   3000

// ========== 传感器 ==========
#define SENSOR_COUNT    8
#define BIAS_SCALE      143     // 偏差缩放系数 1000/7

// 传感器权重表
extern const int8_t code SENSOR_WEIGHT[8];

// ========== 时序 ==========
#define PID_PERIOD_MS   1
#define SPEED_PERIOD_MS 100

// ========== 按键 ==========
sbit BTN_START = P3^4;
sbit BTN_STOP  = P3^3;

// ========== TB6612 方向引脚 ==========
sbit L_IN1 = P2^0;//AIN1
sbit L_IN2 = P2^1;//AIN2
sbit R_IN1 = P2^2;//BIN1
sbit R_IN2 = P2^3;//BIN2
sbit STBY  = P2^5;//STBY
// ========== 看门狗 ==========
#define WDT_TIMEOUT_CFG 0x17    // 使能 + 分频 256, 超时约 1s

#endif
