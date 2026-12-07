#ifndef __BSP_SHELL_H
#define __BSP_SHELL_H

/**
 * @file     bsp_shell.h
 * @brief    BSP 相关 shell 指令（led / key / delaytest / uptime，自注册到用户命令链表）
 */
/*========================= 头文件包含 (Includes) ==========================*/
#include "main.h"

/*========================= 函数声明 (Function Declarations) ===============*/

/**
 * @brief 注册 BSP 相关的 shell 用户命令（led_set / key_get / delaytest / uptime）
 * @note  必须在 shell_init() 之后调用（middleware_Init 里已按此顺序挂好）
 */
void bsp_shell_cmds_init(void);

#endif /* __BSP_SHELL_H */
