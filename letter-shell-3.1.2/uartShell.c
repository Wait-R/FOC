/*
*********************************************************************************************************
*
*	模块名称 : 串口 Shell
*	文件名称 : uartShell.c
*	版    本 : V1.0
*	说    明 : 串口 Shell 自定义命令
*
*	修改记录 :
*		版本号  日期        作者     说明
*		V1.0    2026-07-16  Rain    正式发布
*
*	Copyright (C), 2015-2030, Rain
*
*********************************************************************************************************
*/

#include "bsp.h"
#include "uartShell.h"

/**
 * @brief         传感器数据上报开关标志，1 = 开启, 0 = 关闭
 */
uint8_t sensor_updata_flag = 0;

/**
 * @brief         传感器数据上报间隔 (秒)，最小 1s，默认 2s
 * @note          通过 shell 命令 sensor_updata enable <seconds> 设置
 */
uint16_t sensor_updata_interval = 2;

/**
 * @brief         Shell 命令: sensor_updata
 * @details       用法: sensor_updata <enable|disable> [interval_sec]
 *                - enable:  开启传感器数据上报
 *                - disable: 关闭上报
 *                - interval_sec: 可选参数，上报间隔 (秒)，最小 1，默认 2
 *                示例: sensor_updata enable 5  → 每 5 秒上报一次
 */
void set_sensor_mode(int argc, char *argv[])
{
	if (argc < 2)
	{
		log_i("Usage: sensor_updata <enable|disable> [interval]");
		return;
	}

	if (strcmp(argv[1], "disable") == 0)
	{
		sensor_updata_flag = 0;
		log_d("sensor updata disable");
	}
	else if (strcmp(argv[1], "enable") == 0)
	{
		sensor_updata_flag = 1;
		if (argc >= 3)
		{
			int t = atoi(argv[2]);
			sensor_updata_interval = (t >= 1) ? (uint16_t)t : 1;
		}
		log_d("sensor enable, interval=%ds", sensor_updata_interval);
	}
	else
	{
		log_w("no this mode, use: enable | disable");
	}
}
SHELL_EXPORT_CMD(SHELL_CMD_PERMISSION(0) | SHELL_CMD_TYPE(SHELL_TYPE_CMD_MAIN),
				 sensor_updata, set_sensor_mode,
				 sensor upload\r\nsensor_updata<enable | disable>[interval]\r\ninterval min = 1s);

/**
 * @brief         设置电机状态机状态
 * @details       用法: set_motor_state <IDLE|RUN|M_ERR>
 */
void set_motor_state(int argc, char *argv[])
{
	if(argc < 2)
	{
		log_i("Usage: set_motor_state <IDLE|RUN|M_ERR>");
		return;
	}
	if(strcmp(argv[1], "IDLE") == 0)
	{
		if (MCT_set_state(IDLE) == 0)
		{
			// 成功设置
			log_i("MCT State Set -> IDLE");
		}
		else {
			log_w("MCT State Set FAIL !");
		}
	}
	else if (strcmp(argv[1], "RUN") == 0)
	{
		if (MCT_set_state(RUN) == 0)
		{
			// 成功设置
			log_i("MCT State Set -> RUN");
		}
		else
		{
			log_w("MCT State Set FAIL !");
		}
	}
	else if (strcmp(argv[1], "M_ERR") == 0)
	{
		if (MCT_set_state(M_ERR) == 0)
		{
			// 成功设置
			log_i("MCT State Set -> M_ERR");
		}
		else
		{
			log_w("MCT State Set FAIL !");
		}
	}
	else {
		log_w("no this mode, use: IDLE | RUN | M_ERR");
	}
}
SHELL_EXPORT_CMD(SHELL_CMD_PERMISSION(0) | SHELL_CMD_TYPE(SHELL_TYPE_CMD_MAIN),
				 set_motor_state, set_motor_state,
				 set motor state\r\nset_motor_state<IDLE | RUN | M_ERR>);

/**
 * @brief         Shell 命令: sys_reset
 * @details       软件复位 MCU，延时 600ms 等待日志发送完成后触发 NVIC 系统复位
 */
void sys_reset(void)
{
	log_w("Systeam about to Reset !!!");
	HAL_Delay(600);
	HAL_NVIC_SystemReset();
}
SHELL_EXPORT_CMD(SHELL_CMD_PERMISSION(0) | SHELL_CMD_TYPE(SHELL_TYPE_CMD_FUNC),
				 sys_reset, sys_reset, Systeam Reset);

/**
 * @brief         显示 FOC 系统完整状态信息
 * @details       输出电机状态、母线电压、角度、速度、电流、PID 参数等
 */
void focinfo(void)
{
	const char *state_str = "UNKNOWN";
	switch (MCT_get_state()) {
	case BOOT_UP: state_str = "BOOT_UP"; break;
	case IDLE:    state_str = "IDLE";    break;
	case RUN:     state_str = "RUN";     break;
	case M_ERR:   state_str = "M_ERR";   break;
	}

	shellPrint(&shell, "+----------------------+-------------------+\r\n");
	shellPrint(&shell, "| Parameter            | Value             |\r\n");
	shellPrint(&shell, "+----------------------+-------------------+\r\n");
	shellPrint(&shell, "| Motor State          | %-17s |\r\n", state_str);
	shellPrint(&shell, "| VBUS                 | %-17.2f |\r\n", (double)Foc.v_bus);
	shellPrint(&shell, "| Mech Angle (rad)     | %-17.2f |\r\n", (double)Encoder_getMechanicalAngle());
	shellPrint(&shell, "| Elec Angle (rad)     | %-17.2f |\r\n", (double)Foc.elec_position);
	shellPrint(&shell, "| Velocity (rad/s)     | %-17.2f |\r\n", (double)Foc.velocity);
	shellPrint(&shell, "| Iq (A)               | %-17.3f |\r\n", (double)Foc.i_qd.q);
	shellPrint(&shell, "| Id (A)               | %-17.3f |\r\n", (double)Foc.i_qd.d);

	switch (UsrConfig.control_mode) {
	case CONTROL_MODE_TORQUE_RAMP:
		shellPrint(&shell, "| Control Mode         | %-17s |\r\n", "TORQUE_RAMP");
		shellPrint(&shell, "| Target Iq (A)        | %-17.2f |\r\n", (double)Foc.target_i_qd.q);
		shellPrint(&shell, "| PID_Id P/I/limit     | %.2f/%.1f/%.1f   |\r\n", (double)Foc.pid_i_d.p, (double)Foc.pid_i_d.i, (double)Foc.pid_i_d.limit);
		shellPrint(&shell, "| PID_Iq P/I/limit     | %.2f/%.1f/%.1f   |\r\n", (double)Foc.pid_i_q.p, (double)Foc.pid_i_q.i, (double)Foc.pid_i_q.limit);
		break;
	case CONTROL_MODE_VELOCITY_RAMP:
		shellPrint(&shell, "| Control Mode         | %-17s |\r\n", "VELOCITY_RAMP");
		shellPrint(&shell, "| Target Vel (rad/s)   | %-17.2f |\r\n", (double)Foc.target_velocity);
		shellPrint(&shell, "| PID_Vel P/I/limit    | %.2f/%.2f/%.1f  |\r\n", (double)Foc.pid_velocity.p, (double)Foc.pid_velocity.i, (double)Foc.pid_velocity.limit);
		shellPrint(&shell, "| PID_Iq P/I/limit     | %.2f/%.1f/%.1f   |\r\n", (double)Foc.pid_i_q.p, (double)Foc.pid_i_q.i, (double)Foc.pid_i_q.limit);
		break;
	case CONTROL_MODE_POSITION_RAMP:
		shellPrint(&shell, "| Control Mode         | %-17s |\r\n", "POSITION_RAMP");
		shellPrint(&shell, "| Target Pos           | %-17.2f |\r\n", (double)Foc.target_position);
		shellPrint(&shell, "| Position             | %-17.2f |\r\n", (double)Foc.position);
		shellPrint(&shell, "| PID_Pos P/I/D        | %.2f/%.2f/%.2f |\r\n", (double)Foc.pid_position.p, (double)Foc.pid_position.i, (double)Foc.pid_position.d);
		break;
	case CONTROL_MODE_POSITION_PROFILE:
		shellPrint(&shell, "| Control Mode         | %-17s |\r\n", "POSITION_PROFILE");
		shellPrint(&shell, "| Target Pos           | %-17.2f |\r\n", (double)Foc.target_position);
		shellPrint(&shell, "| Position             | %-17.2f |\r\n", (double)Foc.position);
		break;
	case CONTROL_MODE_POSITION:
		shellPrint(&shell, "| Control Mode         | %-17s |\r\n", "POSITION");
		shellPrint(&shell, "| Target Pos           | %-17.2f |\r\n", (double)Foc.target_position);
		shellPrint(&shell, "| Position             | %-17.2f |\r\n", (double)Foc.position);
		break;
	case CONTROL_MODE_VELOCITY:
		shellPrint(&shell, "| Control Mode         | %-17s |\r\n", "VELOCITY");
		shellPrint(&shell, "| Target Vel (rad/s)   | %-17.2f |\r\n", (double)Foc.target_velocity);
		shellPrint(&shell, "| Velocity (rad/s)     | %-17.2f |\r\n", (double)Foc.velocity);
		shellPrint(&shell, "| PID_Vel P/I/limit    | %.2f/%.2f/%.1f  |\r\n", (double)Foc.pid_velocity.p, (double)Foc.pid_velocity.i, (double)Foc.pid_velocity.limit);
		break;
	default:
		shellPrint(&shell, "| Control Mode         | %-17s |\r\n", "UNKNOWN");
		break;
	}
	shellPrint(&shell, "+----------------------+-------------------+\r\n");
}
SHELL_EXPORT_CMD(SHELL_CMD_PERMISSION(0) | SHELL_CMD_TYPE(SHELL_TYPE_CMD_FUNC),
    focinfo, focinfo, show FOC system info);

/**
 * @brief         设置控制模式
 * @details       用法: ctrl_mode <mode>
 *                torque | velocity_ramp | velocity | position_ramp | position_profile | position
 */
void set_control_mode(int argc, char *argv[])
{
    if (argc < 2) {
        log_i("ctrl_mode: torque | velocity_ramp | velocity | position_ramp | position_profile | position");
        return;
    }
    if (strcmp(argv[1], "torque") == 0)
        UsrConfig.control_mode = CONTROL_MODE_TORQUE_RAMP;
    else if (strcmp(argv[1], "velocity_ramp") == 0)
        UsrConfig.control_mode = CONTROL_MODE_VELOCITY_RAMP;
    else if (strcmp(argv[1], "position_ramp") == 0)
        UsrConfig.control_mode = CONTROL_MODE_POSITION_RAMP;
    else if (strcmp(argv[1], "position_profile") == 0)
        UsrConfig.control_mode = CONTROL_MODE_POSITION_PROFILE;
    else if (strcmp(argv[1], "position") == 0)
        UsrConfig.control_mode = CONTROL_MODE_POSITION;
    else if (strcmp(argv[1], "velocity") == 0)
        UsrConfig.control_mode = CONTROL_MODE_VELOCITY;
    else {
        log_w("unknown mode: %s", argv[1]);
        return;
    }
    log_i("control mode set to %s", argv[1]);
}
SHELL_EXPORT_CMD(SHELL_CMD_PERMISSION(0) | SHELL_CMD_TYPE(SHELL_TYPE_CMD_MAIN),
    ctrl_mode, set_control_mode,
    set control mode\r\nctrl_mode <torque|velocity_ramp|velocity|position_ramp|position_profile|position>);

pid_t *pid_tuning_target = (pid_t *)&Foc.pid_i_d;

/**
 * @brief         设置 / 查看 PID 参数（对象为 pid_tuning_target 指向的 PID）
 * @details       用法: pid [P] [I] [D]
 *                在代码中修改 pid_tuning_target 指向即可切换调参对象
 *                无参数 → 查看  |  有参数 → 设置 P I D
 *                pid <name>         → 查看
 *                pid <name> P I D  → 设置
 *                name: id | iq | vel | pos
 */
void set_pid(int argc, char *argv[])
{
    pid_t *p = pid_tuning_target;

    if (argc == 1) {
        log_i("PID P=%.4f I=%.4f D=%.4f limit=%.2f ramp=%.0f",
              (double)p->p, (double)p->i, (double)p->d,
              (double)p->limit, (double)p->output_ramp);
        return;
    }
    if (argc >= 2) p->p = (float)atof(argv[1]);
    if (argc >= 3) p->i = (float)atof(argv[2]);
    if (argc >= 4) p->d = (float)atof(argv[3]);

    log_i("PID set: P=%.4f I=%.4f D=%.4f",
          (double)p->p, (double)p->i, (double)p->d);
}
SHELL_EXPORT_CMD(SHELL_CMD_PERMISSION(0) | SHELL_CMD_TYPE(SHELL_TYPE_CMD_MAIN),
    pid, set_pid,
    tune PID (target: pid_tuning_target)\r\npid [P] [I] [D]);

/**
 * @brief         打印启动 Logo
 * @details       输出固件版本、编译时间、CPU ID 等信息到终端
 */
void PrintfLogo(void)
{
	uint32_t CPU_Sn0, CPU_Sn1, CPU_Sn2;

	CPU_Sn0 = HAL_GetUIDw0();
	CPU_Sn1 = HAL_GetUIDw1();
	CPU_Sn2 = HAL_GetUIDw2();

	log_i("*************************************************************");
	log_i("    __________  ______   ______________ ");
	log_i("   / ____/ __ \\/ ____/  / ____/_  __/ / ");
	log_i("  / /_  / / / / /      / /     / / / /  ");
	log_i(" / __/ / /_/ / /___   / /___  / / / /___");
	log_i("/_/    \\____/\\____/   \\____/ /_/ /_____/");
	log_i("                                        ");
	log_i("Build:       " __DATE__ " " __TIME__ "");
	log_i("Version:     " SOFTWARE_VERSION "");
	log_i("Copyright:   (C) 2025 Rain@");
	log_i("-------------------------------------------------------------");
	log_i("CPU: STM32G474RET6, SYSCLK: %dMHz, RAM: 128KB, ROM: 512KB",
		  SystemCoreClock / 1000000);
	log_i("UID: 0x%08X 0x%08X 0x%08X", CPU_Sn2, CPU_Sn1, CPU_Sn0);
	log_i("STM32G4xx_HAL_Driver:STM32Cube_FW_G4 V1.6.1");
	log_i("*************************************************************");
}
