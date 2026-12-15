#ifndef __CALIBRATION_H
#define __CALIBRATION_H

#include "myfoc.h"

/**
 * @brief         编码器自动校准入口函数
 *
 * @details       完整校准流程 (共 8 步):
 *
 *   Step 1. 开启六路 PWM 输出
 *   Step 2. 定子磁场顺时针扫过 1 个电周期 (270°→630°, 500 步), 读取编码器中间位置
 *   Step 3. 定子磁场逆时针再扫回 1 个电周期 (630°→270°, 500 步), 读取编码器终点位置
 *   Step 4. 停止驱动电压
 *   Step 5. 根据 mid_angle 与 end_angle 的大小关系判断编码器方向 (CW / CCW)
 *   Step 6. 根据实际机械位移量验证 / 修正预设的极对数
 *   Step 7. 给定固定电角度 270°(3PI/2) 吸入转子 700ms, 记录电角度零点对应的机械角度偏移
 *   Step 8. 停止输出, 置位 is_calibrated = TRUE, 关闭 PWM
 *
 *  校准通过前提:
 *  - 电机空载或轻载 (转子能自由转动)
 *  - 母线电压正常 (Uq=0.5V 能产生足够转矩克服静摩擦)
 *
 * @param[in]     无
 *
 * @return        无
 *                - 成功: is_calibrated = TRUE, encoder_dir / pole_pairs / encoder_offset 已更新
 *                - 失败: 关闭 PWM 后直接 return, is_calibrated 保持 FALSE
 */
void Calibration_init(void);

#endif
