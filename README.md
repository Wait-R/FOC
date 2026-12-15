# STM32G474 FOC 驱动板工程

这是基于 **STM32G474RET6** 的电机驱动板固件仓库。当前 `main` 是板级外设与硬件调试工程，包含 TIM1、USART3、USB 外设初始化，以及电流采样、母线电压、NTC、按键和 MT6701 / MT6816 编码器相关代码。它与旧版闭环控制工程分开存放。

| 分支 | 用途 |
| --- | --- |
| `main` | 当前板级工程和硬件资料。适合核对引脚、调试外设和确认传感器读数。 |
| [`FOC_v1`](https://github.com/Wait-R/FOC/tree/FOC_v1) | 历史 FOC 实现，包含闭环控制代码及旧版调试接口。编译与运行说明见该分支的 README。 |

## 打开和编译

1. 用 Keil µVision 5 打开 [`MDK-ARM/Project.uvprojx`](MDK-ARM/Project.uvprojx)。
2. 安装工程配置指定的 **Keil STM32G4xx DFP 2.2.0**。工程未启用 Arm Compiler 6，请先用与原配置一致的 Arm Compiler 5，不要直接更换编译器。
3. 执行 **Rebuild**。链接布局由 [`stm32g474xx_flash.sct`](MDK-ARM/stm32g474xx_flash.sct) 指定。若要更改外设配置，请用 STM32CubeMX 打开 [`Project.ioc`](Project.ioc)，生成后先检查差异。
4. 初次上板先核对接线、编码器方向和采样读数；确认前不接电机功率或不使能驱动。旧版的参数不要直接沿用到不同板卡或电机上。

## 文件入口

| 入口 | 内容 |
| --- | --- |
| [`Core/Src/main.c`](Core/Src/main.c) | 外设初始化和 10 ms、100 ms、1 s 周期任务入口。 |
| [`BSP/`](BSP/) | 板级采样、按键、编码器和串口辅助代码。 |
| [`Drivers/`](Drivers/) | STM32 HAL 和 CMSIS。 |
| [驱动板原理图](相关资料/驱动板原理图/) | 原理图 PDF 和通信板顶层图。 |
| [MN605-S 电机资料](相关资料/MN605-S电机参数/MN605-S_资料汇总.md) · [TYI5010-KV280 电机资料](相关资料/TYI5010-KV280电机参数/TYI5010-KV280_资料汇总.md) | 电机参数、尺寸与配套参考图纸。 |

> 本次整理核对了工程入口、目标芯片、依赖包和目录。未重新编译或上板验证；`main` 不应视为已验证的闭环控制固件。
