/**
 * @file     middleware.c
 * @brief    中间件层整合实现
 */

/*========================= 头文件包含 (Includes) ==========================*/
#include "middleware.h"
#include "shell.h"
#include "bsp_shell.h"
#include "cmsis_os.h"
#include "easyflash.h"
#include "stdio.h"

/*========================= 宏定义 (Macros) ================================*/

/*========================= 类型定义 (Typedefs) ============================*/

/*========================= 全局变量 (Global Variables) ====================*/

/*========================= 静态变量 (Static Variables) ====================*/

/*========================= 静态函数声明 (Static Function Declarations) ====*/

/*========================= 函数实现 (Function Definitions) ================*/
/**
 * @brief  中间件层初始化
 */
void Middleware_Init(void)
{
    /* 初始化 EasyFlash（env 命令依赖它，须先于 shell 命令注册） */
    easyflash_init();

    /* 初始化 Shell（内部创建 shell 任务，UART4 接收队列已在 BSP_USART_Init 建好） */
    shell_init();

    /* 注册用户命令（env/flash/adc 等，须在 shell_init 之后） */
    bsp_shell_cmds_init();

    printf("Middleware Init Complete\r\n");
}

