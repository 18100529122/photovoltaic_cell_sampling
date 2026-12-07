#ifndef __SHELL_H
#define __SHELL_H

/**
 * @file     shell.h
 * @brief    shell头文件
 */
/*========================= 头文件包含 (Includes) ==========================*/
#include "main.h"

/*========================= 宏定义 (Macros) ================================*/

/*========================= 类型定义 (Typedefs) ============================*/
/* 命令处理函数类型（argc/argv 不含命令名本身：`led_set 0 on` → argc=2, argv[0]="0"） */
typedef void (*shell_cmd_handler_t)(uint8_t argc, char **argv);

/*========================= 全局变量 (Global Variables) ====================*/
extern volatile uint32_t g_shell_heartbeat;   // shell 任务心跳（WatchdogTask 监控卡死用）

/*========================= 函数声明 (Function Declarations) ===============*/
void shell_init(void);

void shell_output(const char *fmt, ...);

/**
 * @brief 注册一条用户命令（供各模块自注册，如 bsp_shell_cmds_init）
 * @note  在 osKernelInitialize 之后、shell 任务开始消费命令前调用（middleware_Init 时机即可）
 */
void shell_register_user_cmd(const char *name, const char *describe, shell_cmd_handler_t handle);

#endif /* __SHELL_H */
