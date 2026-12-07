/**
 * @file     shell.c
 * @brief    shell初始化实现
 */

/*========================= 头文件包含 (Includes) ==========================*/
#include "shell.h"
#include "c_queue.h"
#include "bsp_usart.h"
#include "usart.h"

#include "cmsis_os.h"
#include "FreeRTOS.h"
#include "task.h"

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdarg.h>	 // for va_list, va_start, va_end
/*========================= 宏定义 (Macros) ================================*/
#define SHELL_MAX_LINE_LENGTH 64
#define SHELL_PROMPT		  "> "
#define SHELL_MAX_ARGS		  8	   // 最大参数数量
#define SHELL_OUT_BUF_SIZE	  256  // 输出缓冲区大小
#define SHELL_STACK_SIZE		  (1024 * 4)  // shell 任务栈大小（字节）
#define SHELL_PRIORITY		  osPriorityLow

/*========================= 类型定义 (Typedefs) ============================*/
typedef void (*cb)(uint8_t argc, char **argv);

typedef struct _Shell_ListNode
{
	const char *name;
	cb handle;
	const char *describe;
	struct _Shell_ListNode *next;
} Shell_ListNode;

/*========================= 全局变量 (Global Variables) ====================*/
Shell_ListNode *sys_head = NULL;
Shell_ListNode *user_head = NULL;

volatile uint32_t g_shell_heartbeat = 0;   // shell 任务心跳（WatchdogTask 监控，卡死报警用）

osThreadId_t shellHandle;
const osThreadAttr_t shell_attributes = {
	.name = "shell",
	.stack_size = SHELL_STACK_SIZE,
	.priority = (osPriority_t)SHELL_PRIORITY,
};
/*========================= 静态变量 (Static Variables) ====================*/
static char shell_line_buffer[SHELL_MAX_LINE_LENGTH];
static uint8_t shell_line_index = 0;
static char *argv_buffer[SHELL_MAX_ARGS];  // 用于存储参数指针

/*========================= 静态函数声明 (Static Function Declarations) ====*/
static char shell_get_char(void);
static void shell_put_char(char c);
static void shell_process_command(void);
static void shell_handler(void *arg);
static void shell_task(void);

// 命令管理函数
static Shell_ListNode *create_node(const char *name, const char *describe, cb handler);
static void append_node(Shell_ListNode **head, Shell_ListNode *new_node);
static void traverse_list(Shell_ListNode *head);
static bool search_sys_commands(uint8_t argc, char **argv);
static bool search_user_commands(uint8_t argc, char **argv);
static bool shell_command_handle(uint8_t argc, char **argv);

// 命令
static void sys_help_handle(uint8_t argc, char **argv);
static void sys_reboot_handle(uint8_t argc, char **argv);

static void sys_meminfo_handle(uint8_t argc, char **argv);

/*========================= 函数实现 (Function Definitions) ================*/

/**
 * @brief Shell发送数据（Shell 模块所有对外输出的唯一出口）
 * @note  直接阻塞发送到调试串口 UART4（与 printf 重定向同一通道）
 */
void shell_transmit(uint8_t *data, uint16_t size)
{
	if (data == NULL || size == 0)
	{
		return;
	}
	HAL_UART_Transmit(&huart4, data, size, 100);
}

// Shell获取字符函数，从UART4接收队列中获取
static char shell_get_char(void)
{
	int value;	// 队列存储的是int
	if (uart4_rx_queue.dequeue(&uart4_rx_queue, &value))
	{
		return (char)value;
	}
	return 0;  // 没有字符时返回0
}

// Shell输出函数：格式化后交 shell_transmit 统一发送（shell_transmit 内走 EasyLogger 互斥锁）
void shell_output(const char *fmt, ...)
{
	char buf[SHELL_OUT_BUF_SIZE];  // 临时缓冲区，根据需要调整大小
	va_list args;
	va_start(args, fmt);
	int len = vsnprintf(buf, sizeof(buf), fmt, args);
	va_end(args);
	if (len > 0)
	{
		if (len > (int)(sizeof(buf) - 1))
		{
			len = (int)(sizeof(buf) - 1);  // 截断保护：vsnprintf 返回的是"本应输出"的长度
		}
		shell_transmit((uint8_t *)buf, (uint16_t)len);
	}
}

// Shell发送字符函数，用于回显等
static void shell_put_char(char c)
{
	shell_transmit((uint8_t *)&c, 1);
}


/**
 * @brief Shell初始化
 */
void shell_init(void)
{
	// 创建shell任务
	shellHandle = osThreadNew(shell_handler, NULL, &shell_attributes);
	// 注册系统命令
	append_node(&sys_head, create_node("help", "List all commands", sys_help_handle));
	append_node(&sys_head, create_node("reboot", "Reboot the system", sys_reboot_handle));

	append_node(&sys_head, create_node("meminfo", "Display FreeRTOS heap memory information", sys_meminfo_handle));
	// 用户命令由各模块自行注册（bsp_shell_cmds_init / 以后 app 层命令同理）

	shell_output("\r\nWelcome to STM32 Shell!\r\n");
	shell_output(SHELL_PROMPT);
}

static void shell_handler(void *arg)
{
	while (1)
	{
		shell_task();
		g_shell_heartbeat++;
		osDelay(10);  // 10ms
	}
}

// 创建命令节点
static Shell_ListNode *create_node(const char *name, const char *describe, cb handler)
{
	Shell_ListNode *node = (Shell_ListNode *)malloc(sizeof(Shell_ListNode));
	if (!node)
	{
		shell_output("malloc fail!\r\n");
		return NULL;
	}
	node->name = name;
	node->describe = describe;
	node->handle = handler;
	node->next = NULL;
	return node;
}

// 添加命令节点到链表
static void append_node(Shell_ListNode **head, Shell_ListNode *new_node)
{
	if (*head == NULL)
	{
		*head = new_node;
	}
	else
	{
		Shell_ListNode *current = *head;
		while (current->next != NULL)
		{
			current = current->next;
		}
		current->next = new_node;
	}
}

/**
 * @brief 注册一条用户命令（供各模块自注册，如 bsp_shell_cmds_init）
 * @note  在 osKernelInitialize 之后、shell 任务开始消费命令前调用（middleware_Init 时机即可）
 */
void shell_register_user_cmd(const char *name, const char *describe, shell_cmd_handler_t handle)
{
	append_node(&user_head, create_node(name, describe, handle));
}

// 遍历命令链表并打印
static void traverse_list(Shell_ListNode *head)
{
	Shell_ListNode *current = head;
	while (current != NULL)
	{
		shell_output("%s\t\t%s\r\n", current->name, current->describe);
		current = current->next;
	}
}

// 搜索并执行系统命令
static bool search_sys_commands(uint8_t argc, char **argv)
{
	Shell_ListNode *current = sys_head;
	while (current)
	{
		if (strcmp(argv[0], current->name) == 0)
		{
			current->handle(argc - 1, &argv[1]);
			return true;
		}
		current = current->next;
	}
	return false;
}

// 搜索并执行用户命令
static bool search_user_commands(uint8_t argc, char **argv)
{
	Shell_ListNode *current = user_head;
	while (current)
	{
		if (strcmp(argv[0], current->name) == 0)
		{
			current->handle(argc - 1, &argv[1]);
			return true;
		}
		current = current->next;
	}
	return false;
}

// 命令总处理函数
static bool shell_command_handle(uint8_t argc, char **argv)
{
	bool state = false;
	state = search_sys_commands(argc, argv);

	if (state == true)
	{
		return state;
	}
	state = search_user_commands(argc, argv);

	if (state == false)
	{
		shell_output("\r\n not found this shell command ! command list :\r\n");
		sys_help_handle(0, NULL);
	}
	return state;
}

// 命令处理函数 (解析shell_line_buffer并分发命令)
static void shell_process_command(void)
{
	uint8_t argc = 0;
	char *ptr = shell_line_buffer;
	// shell_output("\r\nCommand: %s\r\n", shell_line_buffer);

	// 简单的命令行解析：分割字符串为参数
	// 跳过开头的空格
	while (*ptr == ' ' && *ptr != '\0')
	{
		ptr++;
	}

	if (*ptr == '\0')
	{  // 空命令
		return;
	}

	// 第一个参数
	argv_buffer[argc++] = ptr;

	while (*ptr != '\0' && argc < SHELL_MAX_ARGS)
	{
		if (*ptr == ' ')
		{
			*ptr = '\0';  // 用 null 终止当前参数
			// 跳过连续的空格
			while (*(ptr + 1) == ' ' && *(ptr + 1) != '\0')
			{
				ptr++;
			}
			if (*(ptr + 1) != '\0')
			{  // 如果不是字符串末尾，则下一个是新参数
				argv_buffer[argc++] = ptr + 1;
			}
		}
		ptr++;
	}

	// 执行命令
	if (argc > 0)
	{
		shell_command_handle(argc, argv_buffer);
	}
}

/**
 * @brief Shell任务处理函数
 */
static void shell_task(void)
{
	char c = shell_get_char();
	if (c != 0)	 // 有字符接收到
	{
		if (c == '\r' || c == '\n')	 // 回车或换行
		{
			shell_line_buffer[shell_line_index] = '\0';	 // 字符串结束符
			shell_process_command();					 // 处理命令
			shell_line_index = 0;
			shell_output(SHELL_PROMPT);
		}
		else if (c == 8 || c == 127)  // 退格键
		{
			if (shell_line_index > 0)
			{
				shell_line_index--;
				shell_put_char('\b');  // 光标回退
				shell_put_char(' ');   // 擦除字符
				shell_put_char('\b');  // 光标回退
			}
		}
		else  // 普通字符
		{
			if (shell_line_index < (SHELL_MAX_LINE_LENGTH - 1))
			{
				shell_line_buffer[shell_line_index++] = c;
				shell_put_char(c);	// 回显
			}
		}
	}
}


// 命令：help
static void sys_help_handle(uint8_t argc, char **argv)
{
	(void)argc;
	(void)argv;
	shell_output("System Commands:\r\n");
	traverse_list(sys_head);
	shell_output("User Commands:\r\n");
	traverse_list(user_head);
}

// 命令：reboot
static void sys_reboot_handle(uint8_t argc, char **argv)
{
	(void)argc;
	(void)argv;
	shell_output("System will reboot...\r\n");
	HAL_NVIC_SystemReset();
}

// 命令：meminfo
static void sys_meminfo_handle(uint8_t argc, char **argv)
{
	(void)argc;
	(void)argv;
	size_t free_heap_size = xPortGetFreeHeapSize();
	size_t minimum_ever_free_heap_size = xPortGetMinimumEverFreeHeapSize();
	shell_output("\r\nHeap Info:\r\n");
	shell_output("  Current Free Heap Size: %d bytes\r\n", free_heap_size);
	shell_output("  Minimum Ever Free Heap Size: %d bytes\r\n", minimum_ever_free_heap_size);
}

