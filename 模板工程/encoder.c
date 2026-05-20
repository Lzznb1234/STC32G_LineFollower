#include "config.h"
#include "encoder.h"

// ========== 左编码器: PWMB 硬件正交解码 4x ==========
// ========== 右编码器: T3 外部计数 + INT0 判向 ==========

static volatile int32_t g_enc_l_cnt;    // 左编码器累计脉冲
static volatile int32_t g_enc_r_cnt;    // 右编码器累计脉冲
static volatile int8_t  g_enc_r_dir;    // 1=正转, -1=反转

static uint16_t g_enc_l_raw;            // 1ms CNTR 快照 (Encoder_Tick 用)
static uint16_t g_enc_r_raw;

static int32_t g_enc_l_prev;            // 100ms 测速快照 (Encoder_UpdateSpeed 用)
static int32_t g_enc_r_prev;

static int16_t g_speed_l;               // 最新速度值
static int16_t g_speed_r;

void Encoder_Init(void)
{
    // ===== 左编码器: PWMB 编码器模式3 =====
    // CH5→P0.0(A相), CH6→P0.1(B相), 避开P2口(TB6612冲突)
    PWMB_PS = 0x0A;                     // C5PS=10, C6PS=10
    PWMB_ENO = 0x00;                    // 禁用所有 PWM 输出, 纯输入

    PWMB_CCER1 = 0x00;
    PWMB_CCMR1 = 0x21;                  // CH5 输入, 滤波 4 时钟
    PWMB_CCMR2 = 0x21;                  // CH6 输入, 滤波 4 时钟
    PWMB_CCER1 = 0x55;                  // 使能 CH5/CH6, 双沿
    PWMB_CCER2 = 0x55;

    PWMB_SMCR = 0x03;                   // 编码器模式3 (TI5+TI6 双沿, 4倍频)
    PWMB_CR1 |= 0x01;                   // 启动 PWMB 计数器

    // ===== 右编码器: T3 外部计数 + INT0 判向 =====
    P0M0 &= ~0x10; P0M1 &= ~0x10;       // P0.4 准双向 (T3 A相)
    P3M0 &= ~0x04; P3M1 &= ~0x04;       // P3.2 准双向 (INT0 B相)

    // --- T3: 外部计数, A相 (P0.4) ---
    T3_CT = 1;                          // 外部计数模式
    T3L = 0x00;
    T3H = 0x00;                         // 从 0 开始计
    T3R = 1;                            // 启动 T3

    // --- INT0: B相 (P3.2) 下降沿中断, 判方向 ---
    IT0 = 1;                            // 下降沿触发
    EX0 = 1;                            // 使能 INT0 中断
}

// ---- INT0 ISR: B相下降沿, 读A相判向 ----
void INT0_ISR(void) interrupt 0
{
    if (P04)                            // A=高 → 正转
        g_enc_r_dir = 1;
    else                                // A=低 → 反转
        g_enc_r_dir = -1;
}

// ---- 每 1ms 调用 (T0 ISR 中) ----
void Encoder_Tick(void)
{
    uint16_t cnt_l, cnt_r;

    // 左编码器: 读 PWMB 16位计数器, 增量累加 (硬件自动判向)
    cnt_l = (PWMB_CNTRH << 8) | PWMB_CNTRL;
    g_enc_l_cnt += (int16_t)(cnt_l - g_enc_l_raw);
    g_enc_l_raw = cnt_l;

    // 右编码器: 读 T3 16位计数器, 增量累加 + 软件判向
    cnt_r = (T3H << 8) | T3L;
    g_enc_r_cnt += (int16_t)(cnt_r - g_enc_r_raw) * g_enc_r_dir;
    g_enc_r_raw = cnt_r;
}

// ---- 每 100ms 调用 (主循环中) ----
void Encoder_UpdateSpeed(void)
{
    int32_t delta_l, delta_r;

    delta_l = g_enc_l_cnt - g_enc_l_prev;
    delta_r = g_enc_r_cnt - g_enc_r_prev;

    g_enc_l_prev = g_enc_l_cnt;
    g_enc_r_prev = g_enc_r_cnt;

    // 每 100ms 的脉冲数 → 每秒脉冲数 = delta * 10
    // 速度映射到 -1000~1000 约需缩放系数。这里先用原始脉冲数。
    g_speed_l = (int16_t)delta_l;
    g_speed_r = (int16_t)delta_r;
}

int16_t Encoder_GetSpeedL(void)
{
    return g_speed_l;
}

int16_t Encoder_GetSpeedR(void)
{
    return g_speed_r;
}

void Encoder_Clear(void)
{
    g_enc_l_cnt = 0;
    g_enc_r_cnt = 0;
    g_enc_l_raw = (PWMB_CNTRH << 8) | PWMB_CNTRL;
    g_enc_r_raw = (T3H << 8) | T3L;
    g_enc_l_prev = 0;
    g_enc_r_prev = 0;
    g_enc_r_dir  = 1;
}
