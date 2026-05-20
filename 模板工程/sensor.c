#include "config.h"
#include "sensor.h"

// 权重表: 中心低密度, 两侧高密度
const int8_t code SENSOR_WEIGHT[8] = {-7, -5, -3, -1, 1, 3, 5, 7};

static uint8_t  g_sensor_raw;       // 消抖后的原始值
static int16_t  g_last_deviation;   // 上次偏差（用于全白/全黑保持）

void Sensor_Init(void)
{
    // P6.0~P6.7 准双向输入
    P6M0 = 0x00;
    P6M1 = 0x00;

    g_sensor_raw = 0xFF;            // 初始全白
    g_last_deviation = 0;
}

uint8_t Sensor_GetRaw(void)
{
    uint8_t raw1, raw2;

    raw1 = P6;                      // 第一次读
    raw2 = P6;                      // 第二次读

    if (raw1 == raw2)               // 两次一致 → 有效
        g_sensor_raw = raw1;
    // 不一致 → 保持上次有效值

    return g_sensor_raw;
}

int16_t Sensor_Read(void)
{
    uint8_t raw;
    int16_t sum_w, sum_b, deviation;
    uint8_t i;

    raw = Sensor_GetRaw();

    // 全白 (0xFF): 冲出赛道 → 保持上次偏差
    if (raw == 0xFF) {
        return g_last_deviation;
    }

    // 全黑 (0x00): 十字路口 → 直行
    if (raw == 0x00) {
        g_last_deviation = 0;
        return 0;
    }

    // 加权平均
    sum_w = 0;
    sum_b = 0;

    for (i = 0; i < 8; i++) {
        if (!(raw & (1 << i))) {    // bit_i == 0 → 黑线
            sum_w += SENSOR_WEIGHT[i];
            sum_b += 1;
        }
    }

    // 无黑线检测 → 保持
    if (sum_b == 0) {
        return g_last_deviation;
    }

    // 偏差 = sum_w * 143 / sum_b  → 映射到 -1000~+1000
    deviation = (sum_w * BIAS_SCALE) / sum_b;

    g_last_deviation = deviation;
    return deviation;
}
