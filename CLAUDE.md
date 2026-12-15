# STM32G474 FOC v3 — CLAUDE.md

## 项目概述
基于 STM32G474RET6 的 FOC（磁场定向控制）电机驱动器固件项目。

## 关键规范文件
所有编码规范、注释格式、命名约定等详见 [PROJECT_RULES.md](PROJECT_RULES.md)，
编写或修改任何代码前必须遵守其中规定。

## 核心要点
- 所有 .c/.h 源文件使用 **GB2312 编码**
- 注释使用 **Doxygen 格式**（@brief / @details / @param[in/out/in,out] / @return）
- 代码风格遵循 PROJECT_RULES.md 中的规范
- 文件组织: `BSP/` 底层驱动, `FOC/` 核心算法, `Debug/` 调试工具
- 修改和添加注释的范围仅限于 BSP、FOC、Debug文件夹中的文件，不要修改STM32 HAL库的文件
