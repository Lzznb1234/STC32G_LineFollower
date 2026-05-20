# STC32G PID 循迹小车 — 方案说明

> 主控: STC32G12K128 @ 24MHz | 驱动: TB6612 | 电机: 直流减速电机 + 增量式正交编码器 | 架构: 两驱三轮

---

## 一、定时器分配

| 定时器           | 用途             | 引脚                         | 说明          |
| ------------- | -------------- | -------------------------- | ----------- |
| **PWMA CH1**  | 左电机 PWM（20kHz） | P1.0 → TB6612 L_PWM        | 边沿对齐模式1     |
| **PWMA CH2**  | 右电机 PWM（20kHz） | P1.2 → TB6612 R_PWM        | 边沿对齐模式1     |
| **GPIO**      | TB6612 方向控制    | P2.0=L_IN1, P2.1=L_IN2     | 单极性驱动       |
|               |                | P2.2=R_IN1, P2.3=R_IN2     |             |
| **PWMB**      | 左编码器（硬件正交 4x）  | CH5P=A相, CH6P=B相           | 编码器模式3      |
| **T3 + INT0** | 右编码器（软件解码）     | P0.4(T3)=A相, P3.2(INT0)=B相 | B下降沿判向      |
| **T0**        | 1ms 系统心跳       | —                          | 16位自动重载, 1T |
| **T1**        | UART 波特率       | P3.0 TX, P3.1 RX           | 115200bps   |

**驱动方式：单极性** — PWM 引脚调速，GPIO 电平控制方向。

---

## 二、文件结构

```
stc32g_encoder_demo/
├── stc32g.h          # 寄存器定义（含 PWMA/PWMB 全部寄存器）
├── config.h          # 集中常量（主频、PWM参数、编码器参数、引脚、PID默认值）
├── motor.h / motor.c # TB6612 电机驱动
├── encoder.h / encoder.c # 双编码器测速
├── pid.h / pid.c     # 位置式 PID 控制器
├── sensor.h / sensor.c   # 循迹传感器（stub）
├── main.c            # 主程序
└── STC32G12K128/     # Keil 工程目录
```

---

## 三、模块说明

### 3.1 电机驱动（motor.c）

```
Motor_Init()           — 初始化 PWMA + GPIO 方向引脚
Motor_SetSpeed(L, R)   — 设置左右轮速度（-1000 ~ +1000）
Motor_Brake()          — 紧急刹停
```

TB6612 控制逻辑：

| IN1 | IN2 | PWM | 状态  |
| --- | --- | --- | --- |
| 1   | 0   | PWM | 正转  |
| 0   | 1   | PWM | 反转  |
| 1   | 1   | —   | 制动  |
| 0   | 0   | —   | 滑行  |

### 3.2 编码器（encoder.c）

**左编码器 — PWMB 硬件正交解码：**

- PWMB 配置为编码器模式3（SMS=011），TI5+TI6 双沿输入，4倍频
- 13 线 × 30:1 减速比 × 4 = 1560 脉冲/轮转
- 读取 `PWMB_CNTR` 获取 16 位带符号计数值
- 约 0xEFFF 阈值判断正向/负向

**右编码器 — T3 + INT0 软件解码：**

- T3 设为外部计数模式，A 相上升沿自动计数
- INT0（P3.2）设为 B 相下降沿中断，读 A 相电平判方向
- A=高（B下降沿时）→ 正转 +1；A=低 → 反转 -1
- 32 位累加器 `g_enc_r_pos` 记录总位置

**公共接口：**

```
Encoder_Init()          — 初始化双编码器
Encoder_Tick()          — T0 ISR 中调用（1ms）
Encoder_UpdateSpeed()   — 主循环中调用（100ms 更新）
Encoder_GetSpeed_L/R()  — 获取带符号速度值
Encoder_Clear()         — 清零
```

### 3.3 PID 控制器（pid.c）

位置式 PID，定点数运算（增益 ×100）：

```
PID_Init(pid, kp, ki, kd)  — 初始化，默认 KP=40, KI=0, KD=60
PID_Calc(pid, error)        — 计算输出
PID_Reset(pid)              — 清零积分和历史
```

- 积分限幅 ±3000（抗饱和）
- 输出限幅 ±3000
- 差速转向：`左 = BASE + pid_out`, `右 = BASE - pid_out`

### 3.4 传感器（sensor.c）

当前为 stub（返回 0），接口预留：

```
Sensor_Init()     — 初始化 GPIO/ADC
Sensor_Read()     — 返回 -1000 ~ +1000（负=偏左, 正=偏右）
```

---

## 四、主程序流程

```
main()
  ├── 系统初始化（WTST, EAXFR, CKCON, GPIO）
  ├── Motor_Init()
  ├── Encoder_Init()
  ├── Sensor_Init()
  ├── Uart_Init()
  ├── PID_Init()
  ├── T0 1ms 初始化
  └── EA = 1

while(1)
  ├── [每1ms] Sensor_Read → PID_Calc → Motor_SetSpeed
  └── [每100ms] Encoder_UpdateSpeed → printf 速度
```

中断服务：

- **T0 ISR**：`flag_1ms = 1`, `Encoder_Tick()`
- **INT0 ISR**：B 相下降沿 → 读 A 相 → `g_enc_r_pos++` 或 `--`

---

## 五、关键参数

| 参数        | 值          | 说明                                          |
| --------- | ---------- | ------------------------------------------- |
| 主频        | 24MHz      |                                             |
| PWM 频率    | 20kHz      | ARR=1199, PSC=0 |
| PID 频率    | 1kHz       |                                             |
| 测速周期      | 100ms      |                                             |
| 编码器线数     | 13 PPR     |                                             |
| 减速比       | 30:1       |                                             |
| 左编码器分辨率   | 1560 脉冲/轮转 | 4倍频                                         |
| 右编码器分辨率   | 390 脉冲/轮转  | 1倍频+方向                                      |
| PID 默认 KP | 0.40       |                                             |
| PID 默认 KD | 0.60       |                                             |
| 基础速度      | 500        | 范围 -1000~+1000                              |

---

## 六、注意事项

1. **PWMB 引脚映射**：默认 `PWMB_PS=0x00` 下 CH5P/CH6P 的物理引脚需对照数据手册确认，避免与 TB6612 方向引脚冲突
2. **编码器方向验证**：首次上电后转动轮子，正转应输出正数。若方向反，交换 A/B 相接线
3. **传感器待实现**：`sensor.c` 当前返回 0，循迹传感器需要后续接入
4. **PID 调参**：通过修改 `config.h` 中的默认值或运行时通过 UART 指令修改 `g_pid` 结构体
5. **左编码器分辨率 4x**：PWMB 硬件正交模式自动完成，`PULSE_PER_WHEEL_REV = 1560`
6. **右编码器分辨率 1x**：软件解码只捕获 B 相下降沿，分辨率低于左编码器，但对循迹 PID 足够
