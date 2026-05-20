#include "config.h"
#include "motor.h"
#include "encoder.h"
#include "pid.h"
#include "sensor.h"
#include "uart.h"

// ========== 全局状态 ==========
bit flag_1ms;
bit flag_100ms;
bit g_running;

static int16_t g_deviation;
static int16_t g_pid_out;
static PID_t  g_pid;

// ========== 函数声明 ==========
void System_Init(void);
void T0_Init(void);
void INT1_Init(void);
//void WDT_Init(void);
//void WDT_Feed(void);

// ========== 主程序 ==========
void main(void)
{
    System_Init();
    Motor_Init();
    Encoder_Init();
    Sensor_Init();
    Uart_Init();
    PID_Init(&g_pid, KP_DEFAULT, KI_DEFAULT, KD_DEFAULT);
//    WDT_Init();
    T0_Init();
    INT1_Init();
    EA = 1;                         // 开启总中断

//    printf("=== STC32G Line Follower Ready ===\r\n");
//    printf("KP=%d KD=%d BASE=%d\r\n", KP_DEFAULT, KD_DEFAULT, BASE_SPEED);
//    printf("Press START (P3.4) to begin...\r\n");

    while (1)
    {
			Motor_SetSpeed(200,200);
//        // ---- 1ms PID 控制循环 ----
//        if (flag_1ms) {
//            flag_1ms = 0;

//            if (g_running) {
//                // 传感器 → PID → 电机
//                g_deviation = Sensor_Read();
//                g_pid_out   = PID_Calc(&g_pid, g_deviation);
//                {
//                    int16_t L = BASE_SPEED + g_pid_out;
//                    int16_t R = BASE_SPEED - g_pid_out;
//                    // 限幅
//                    if (L > SPEED_MAX)  L = SPEED_MAX;
//                    if (L < SPEED_MIN)  L = SPEED_MIN;
//                    if (R > SPEED_MAX)  R = SPEED_MAX;
//                    if (R < SPEED_MIN)  R = SPEED_MIN;
//                    Motor_SetSpeed(L, R);
//                }
//            } else {
//                // 待机状态: 检测启动键 (1ms 轮询 + 消抖)
//                static uint8_t btn_debounce = 0;
//                if (BTN_START == 0) {
//                    if (++btn_debounce > 50) {  // 按住 50ms 确认
//                        btn_debounce = 0;
//                        g_running = 1;
//                        Encoder_Clear();
//                        PID_Reset(&g_pid);
//                        g_deviation = 0;
//                        g_pid_out   = 0;
////                        printf("=== GO! ===\r\n");
//                    }
//                } else {
//                    btn_debounce = 0;
//                }
//            }
//        }

        // ---- 100ms 串口遥测 ----
//        if (flag_100ms) {
//            flag_100ms = 0;
//            Encoder_UpdateSpeed();
//            printf("L:%d R:%d bias:%d pid:%d\r\n",
//                   Encoder_GetSpeedL(), Encoder_GetSpeedR(),
//                   g_deviation, g_pid_out);
//        }
    }
}

// ========== 系统初始化 ==========
void System_Init(void)
{
    EAXFR = 1;                      // 使能扩展 SFR
    CKCON = 0x00;                   // 外部总线最快速
    WTST  = 0x00;                   // 程序等待 = 0

    // 所有端口初始为准双向
    P0M0 = 0x00; P0M1 = 0x00;
    P1M0 = 0x00; P1M1 = 0x00;
    P2M0 = 0x00; P2M1 = 0x00;
    P3M0 = 0x00; P3M1 = 0x00;
    P4M0 = 0x00; P4M1 = 0x00;
    P5M0 = 0x00; P5M1 = 0x00;
    P6M0 = 0x00; P6M1 = 0x00;
    P7M0 = 0x00; P7M1 = 0x00;
}

// ========== T0: 1ms 系统心跳 (16位自动重载, 1T模式) ==========
void T0_Init(void)
{
    TM0PS = 0x00;                   // 预分频 = 0
    AUXR |= 0x80;                   // 1T 模式
    TMOD &= 0xF0;                   // 模式0: 16位自动重载
    // 1ms = 24000 周期 @ 24MHz → 重载 = 65536 - 24000 = 41536 = 0xA240
    TL0 = 0x40;
    TH0 = 0xA2;
    TF0 = 0;
    TR0 = 1;                        // 启动 T0
    ET0 = 1;                        // 使能 T0 中断
}

// ---- T0 中断服务 (1ms) ----
void T0_ISR(void) interrupt 1
{
    static uint8_t tick_100ms = 0;

    flag_1ms = 1;
    Encoder_Tick();
//    WDT_Feed();

    if (++tick_100ms >= 100) {
        tick_100ms = 0;
        flag_100ms = 1;
    }
}

// ========== INT1: 急停中断 (P3.3 下降沿) ==========
void INT1_Init(void)
{
    IT1 = 1;                        // 下降沿触发
    EX1 = 1;                        // 使能 INT1
    PX1 = 1;                        // 高优先级
}

void INT1_ISR(void) interrupt 2
{
    g_running = 0;
    Motor_Brake();
    PID_Reset(&g_pid);
    Uart_SendStr("=== EMERGENCY STOP ===\r\n");
}

