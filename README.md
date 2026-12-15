# FOC

基于 STM32G474RET6 的永磁同步电机 FOC（磁场定向）驱动器固件，带编码器、三相电流采样、保护、USB 调试接口和串口命令行。

## 硬件平台

- MCU：STM32G474RET6（Cortex-M4F）
- 功率级：三相全桥，TIM1 输出互补 PWM，ADC1 注入通道在 PWM 中点触发采三相电流
- 编码器：MT6701（SSI，14 位）或 MT6816（SPI），二选一
- 采样：三路 NTC 温度、母线电压、三相电流
- 调试：USB CDC 虚拟串口 + USART 命令行（letter-shell）

## 功能

- **六种控制模式**（`FOC/motor_config.h`）：
  - `TORQUE_RAMP` 电流模式
  - `VELOCITY_RAMP` 速度-电流模式
  - `POSITION_RAMP` 角度-电流模式
  - `POSITION_PROFILE` 角度-速度-电流模式
  - `POSITION` 位置闭环
  - `VELOCITY` 速度闭环
- 电机状态机（`FOC/mc_fsm.c`）：`BOOT_UP`（上电校准）→ `IDLE` / `RUN`，故障进入 `M_ERR`。
- 电角度/编码器校准与零点标定（`FOC/calibration.c`）。
- 保护（`FOC/protect.c`）：欠压、过压、过温、过流等故障检测与停机。
- 运行时组件：easyLogger 日志、letter-shell 3.1.2 命令行、CherryRB 环形缓冲、IWDG 看门狗。
- 参数配置与调参通过串口 shell 完成，支持 USB CDC 与 UART 两种接入方式。

## 目录结构

```
Core/        CubeMX 生成的 HAL 初始化代码
BSP/         板级驱动：ADC（相电流/母线/NTC）、MT6701/MT6816 编码器、按键、串口打印
FOC/         核心算法：FOC 变换、PID、PWM/电流环、编码器、校准、保护、状态机
Debug/       调试工具：DWT 计时、VOFA+ 波形输出
USB_Device/  USB CDC 设备
easylogger/  letter-shell-3.1.2/  CherryRB-1.0.0/   第三方组件
MDK-ARM/     Keil 工程 FOC_v3.uvprojx（含分散加载文件 stm32g474xx_flash.sct）
FOC_v3.ioc   CubeMX 工程文件
```

## 编译

用 Keil MDK 5 打开 `MDK-ARM/FOC_v3.uvprojx`，目标芯片 STM32G474RETx。

- 源码按 `PROJECT_RULES.md` 要求使用 **GB2312 编码**，注释为 Doxygen 格式；修改 `BSP/`、`FOC/`、`Debug/` 时请保持该约定。
- 编译产物（`MDK-ARM/FOC_v3/`、`.map`、`.hex` 等）与本机设置已由 `.gitignore` 排除；`stm32g474xx_flash.sct` 被工程直接引用，必须保留在仓库中。
