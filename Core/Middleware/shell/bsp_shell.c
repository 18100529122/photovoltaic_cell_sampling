/**
 * @file     bsp_shell.c
 * @brief    用户 shell 指令实现（自注册：bsp_shell_cmds_init → shell_register_user_cmd）
 * @note     命令移植自原 letter_shell 的 shell_cmd_list.c（argc/argv 不含命令名本身）
 */

/*========================= 头文件包含 (Includes) ==========================*/
#include "bsp_shell.h"
#include "shell.h"
#include "data_structure.h"
#include "data_process.h"
#include "env_parameter.h"
#include "bsp_can.h"
#include "bsp_flash.h"
#include "easyflash.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/*========================= 宏定义 (Macros) ================================*/

/*========================= 类型定义 (Typedefs) ============================*/

/*========================= 全局变量 (Global Variables) ====================*/

/*========================= 静态变量 (Static Variables) ====================*/

/*========================= 静态函数声明 (Static Function Declarations) ====*/
static void cantest_handle(uint8_t argc, char **argv);
static void flash_erase_handle(uint8_t argc, char **argv);
static void flash_write_handle(uint8_t argc, char **argv);
static void flash_read_handle(uint8_t argc, char **argv);
static void env_get_handle(uint8_t argc, char **argv);
static void env_set_handle(uint8_t argc, char **argv);
static void env_del_handle(uint8_t argc, char **argv);
static void env_print_handle(uint8_t argc, char **argv);
static void env_set_master_handle(uint8_t argc, char **argv);
static void env_set_vs_handle(uint8_t argc, char **argv);
static void env_set_cur_handle(uint8_t argc, char **argv);
static void env_set_temp_handle(uint8_t argc, char **argv);
static void env_set_can_addr_handle(uint8_t argc, char **argv);
static void env_set_print_adc_handle(uint8_t argc, char **argv);
static void adc_print_handle(uint8_t argc, char **argv);
static void reset_all_env_handle(uint8_t argc, char **argv);
static void set_all_v_handle(uint8_t argc, char **argv);
static void set_all_c_handle(uint8_t argc, char **argv);
static void set_all_t_handle(uint8_t argc, char **argv);
static void set_can_send_f_handle(uint8_t argc, char **argv);

/*========================= 函数实现 (Function Definitions) ================*/

/**
 * @brief 注册用户 shell 命令
 * @note  在 shell_init() 之后调用（middleware_Init 里已按此顺序挂好）
 */
void bsp_shell_cmds_init(void)
{
	shell_register_user_cmd("cantest",            "test CAN send", cantest_handle);
	// shell_register_user_cmd("flash_erase",        "erase flash: flash_erase <page>|all", flash_erase_handle);
	// shell_register_user_cmd("flash_write",        "write flash: flash_write <addr> <data1> <data2> ...", flash_write_handle);
	// shell_register_user_cmd("flash_read",         "read flash: flash_read <addr> <len>", flash_read_handle);
	shell_register_user_cmd("env_get",            "get env: env_get <key>", env_get_handle);
	shell_register_user_cmd("env_set",            "set env: env_set <key> <value>", env_set_handle);
	shell_register_user_cmd("env_del",            "delete env: env_del <key>", env_del_handle);
	shell_register_user_cmd("env_print",          "print all envs: env_print", env_print_handle);
	shell_register_user_cmd("set_master",     "set master/slave: set_master 1|0", env_set_master_handle);
	shell_register_user_cmd("set_vs",         "set vs k/b: set_vs <0-11> <k> <b>", env_set_vs_handle);
	shell_register_user_cmd("set_cur",        "set cur k/b: set_cur <0-11> <k> <b>", env_set_cur_handle);
	shell_register_user_cmd("set_temp",       "set temp k/b: set_temp <0-1> <k> <b>", env_set_temp_handle);
	shell_register_user_cmd("set_can_addr",   "set CAN node address: set_can_addr <addr>", env_set_can_addr_handle);
	shell_register_user_cmd("print_adc",  "set ADC print enable: print_adc <1|0>", env_set_print_adc_handle);
	// shell_register_user_cmd("adc_print",          "print ADC data: adc_print", adc_print_handle);
	shell_register_user_cmd("reset_all_env",      "reset all env to factory defaults: reset_all_env", reset_all_env_handle);
	shell_register_user_cmd("set_all_v",          "set all voltage k/b: set_all_v <k> <b>", set_all_v_handle);
	shell_register_user_cmd("set_all_c",          "set all current k/b: set_all_c <k> <b>", set_all_c_handle);
	shell_register_user_cmd("set_all_t",          "set all temp k/b: set_all_t <k> <b>", set_all_t_handle);
	shell_register_user_cmd("set_can_send_f",     "set CAN send period (sec, default 1): set_can_send_f <sec>", set_can_send_f_handle);
}

// cantest：CAN 发送测试
static void cantest_handle(uint8_t argc, char **argv)
{
	ResultData_t testData;
	int i;

	(void)argc;
	(void)argv;

	shell_output("Starting CAN test...\r\n");

	/* 填充测试数据 */
	for (i = 0; i < 12; i++)
	{
		testData.voltage[i] = 1.23f + i * 0.1f;
		testData.current[i] = 0.56f + i * 0.05f;
	}
	testData.temperature[0] = 25.5f;
	testData.temperature[1] = 30.2f;

	/* 发送数据 */
	if (BSP_CAN_SendData(&testData) == CAN_OK)
	{
		shell_output("CAN data sent successfully!\r\n");
	}
	else
	{
		shell_output("CAN send failed!\r\n");
	}
}

// flash_erase <page>|all：擦除内部 Flash 数据区
static void flash_erase_handle(uint8_t argc, char **argv)
{
	HAL_StatusTypeDef status;
	uint32_t actual_page;

	if (argc < 1)
	{
		shell_output("Usage: flash_erase <page>|all\r\n");
		return;
	}

	shell_output("Flash info: DATA_START=0x%08X, PAGE_SIZE=%u, PAGE_COUNT=%u\r\n",
	             (unsigned int)FLASH_DATA_START_ADDR, (unsigned int)FLASH_PAGE_SIZE, (unsigned int)FLASH_DATA_PAGE_COUNT);

	if (strcmp(argv[0], "all") == 0)
	{
		actual_page = (FLASH_DATA_START_ADDR - FLASH_BASE) / FLASH_PAGE_SIZE;
		shell_output("Erasing all %u pages starting from page %u...\r\n",
		             (unsigned int)FLASH_DATA_PAGE_COUNT, (unsigned int)actual_page);
		status = BSP_FLASH_EraseAllData();
	}
	else
	{
		int page = atoi(argv[0]);
		if (page < 0 || page >= (int)FLASH_DATA_PAGE_COUNT)
		{
			shell_output("Invalid page! (0-%u)\r\n", (unsigned int)(FLASH_DATA_PAGE_COUNT - 1));
			return;
		}
		actual_page = (FLASH_DATA_START_ADDR - FLASH_BASE) / FLASH_PAGE_SIZE + page;
		shell_output("Erasing logical page %d (physical page %u)...\r\n", page, (unsigned int)actual_page);
		status = BSP_FLASH_ErasePage(page);
	}

	if (status == HAL_OK)
	{
		shell_output("Erase done!\r\n");
	}
	else
	{
		shell_output("Erase failed! (status=%d)\r\n", (int)status);
	}
}

// flash_write <addr> <data1> <data2> ...：写内部 Flash（目标须已擦除）
static void flash_write_handle(uint8_t argc, char **argv)
{
	HAL_StatusTypeDef status;
	uint32_t addr;
	uint8_t data[128];
	int i;
	int data_len;

	if (argc < 2)
	{
		shell_output("Usage: flash_write <addr> <data1> <data2> ...\r\n");
		return;
	}

	addr = strtoul(argv[0], NULL, 0);
	if (addr < FLASH_DATA_START_ADDR || addr >= FLASH_DATA_END_ADDR)
	{
		shell_output("Invalid addr! (0x%08X-0x%08X)\r\n",
		             (unsigned int)FLASH_DATA_START_ADDR, (unsigned int)(FLASH_DATA_END_ADDR - 1));
		return;
	}

	data_len = argc - 1;
	if (data_len > 128) { data_len = 128; }

	for (i = 0; i < data_len; i++)
	{
		data[i] = (uint8_t)strtoul(argv[1 + i], NULL, 0);
	}

	shell_output("Writing %d bytes to 0x%08X...\r\n", data_len, (unsigned int)addr);

	status = BSP_FLASH_Write(addr, data, (uint32_t)data_len);

	if (status == HAL_OK)
	{
		shell_output("Write done!\r\n");
	}
	else
	{
		shell_output("Write failed! (status=%d)\r\n", (int)status);
	}
}

// flash_read <addr> <len>：读内部 Flash 并十六进制转储
static void flash_read_handle(uint8_t argc, char **argv)
{
	uint32_t addr;
	uint32_t len;
	uint8_t data[128];
	int i;

	if (argc < 2)
	{
		shell_output("Usage: flash_read <addr> <len>\r\n");
		return;
	}

	addr = strtoul(argv[0], NULL, 0);
	len = strtoul(argv[1], NULL, 0);

	if (addr < FLASH_DATA_START_ADDR || (addr + len) > FLASH_DATA_END_ADDR)
	{
		shell_output("Invalid addr/len! (0x%08X-0x%08X)\r\n",
		             (unsigned int)FLASH_DATA_START_ADDR, (unsigned int)(FLASH_DATA_END_ADDR - 1));
		return;
	}

	if (len > 128) { len = 128; }

	BSP_FLASH_Read(addr, data, len);

	shell_output("Read %u bytes from 0x%08X:\r\n", (unsigned int)len, (unsigned int)addr);

	for (i = 0; i < (int)len; i++)
	{
		if (i % 16 == 0)
		{
			if (i > 0) { shell_output("\r\n"); }
			shell_output("  %04X: ", (unsigned int)(addr + i - FLASH_DATA_START_ADDR));
		}
		shell_output("%02X ", (unsigned)data[i]);
	}
	shell_output("\r\n");
}

// env_get <key>：读环境变量
static void env_get_handle(uint8_t argc, char **argv)
{
	if (argc < 1)
	{
		shell_output("Usage: env_get <key>\r\n");
		return;
	}

	const char *value = ef_get_env(argv[0]);
	if (value == NULL)
	{
		shell_output("Env '%s' not found!\r\n", argv[0]);
		return;
	}

	shell_output("Env '%s' = '%s'\r\n", argv[0], value);
}

// env_set <key> <value>：写环境变量（即写即存）
static void env_set_handle(uint8_t argc, char **argv)
{
	EfErrCode err;

	if (argc < 2)
	{
		shell_output("Usage: env_set <key> <value>\r\n");
		return;
	}

	err = ef_set_and_save_env(argv[0], argv[1]);
	if (err == EF_NO_ERR)
	{
		shell_output("Env '%s' set to '%s' and saved!\r\n", argv[0], argv[1]);
	}
	else
	{
		shell_output("Set env failed! Error: %d\r\n", (int)err);
	}
}

// env_del <key>：删除环境变量
static void env_del_handle(uint8_t argc, char **argv)
{
	EfErrCode err;

	if (argc < 1)
	{
		shell_output("Usage: env_del <key>\r\n");
		return;
	}

	err = ef_del_and_save_env(argv[0]);
	if (err == EF_NO_ERR)
	{
		shell_output("Env '%s' deleted and saved!\r\n", argv[0]);
	}
	else
	{
		shell_output("Delete env failed! Error: %d\r\n", (int)err);
	}
}

// env_print：打印所有环境变量
static void env_print_handle(uint8_t argc, char **argv)
{
	if (argc > 0)
	{
		shell_output("Usage: env_print\r\n");
		return;
	}

	/* 使用EasyFlash自带的函数打印所有env（ef_print 底层走 printf → UART4） */
	shell_output("=== Env List ===\r\n");
	ef_print_env();
}

// env_set_master 1|0：设置主/从机（延时后重启生效）
static void env_set_master_handle(uint8_t argc, char **argv)
{
	int is_master;

	if (argc != 1)
	{
		shell_output("Usage: env_set_master 1|0\r\n");
		return;
	}

	is_master = atoi(argv[0]);

	shell_output("Set node role to %s, system will reboot in 5 seconds...\r\n",
	             is_master ? "master" : "slave");

	if (is_master)
	{
		EnvParameter_SwitchToMaster();
	}
	else
	{
		EnvParameter_SwitchToSlave();
	}
}

// env_set_vs <0-11> <k> <b>：设置电压通道标定
static void env_set_vs_handle(uint8_t argc, char **argv)
{
	float k_array[ADC_CH_VOLTAGE_COUNT];
	float b_array[ADC_CH_VOLTAGE_COUNT];
	int channel;
	float k, b;
	EfErrCode err;
	int i;

	if (argc != 3)
	{
		shell_output("Usage: env_set_vs <0-11> <k> <b>\r\n");
		return;
	}

	channel = atoi(argv[0]);
	k = (float)atof(argv[1]);
	b = (float)atof(argv[2]);

	if (channel < 0 || channel >= ADC_CH_VOLTAGE_COUNT)
	{
		shell_output("Invalid channel! (0-11)\r\n");
		return;
	}

	/* 读取现有值或使用默认值 */
	{
		const char *value = ef_get_env("vs_k");
		if (value) { StringToFloatArray(value, k_array, ADC_CH_VOLTAGE_COUNT); }
		else       { for (i = 0; i < ADC_CH_VOLTAGE_COUNT; i++) { k_array[i] = 1.0f; } }
	}
	{
		const char *value = ef_get_env("vs_b");
		if (value) { StringToFloatArray(value, b_array, ADC_CH_VOLTAGE_COUNT); }
		else       { for (i = 0; i < ADC_CH_VOLTAGE_COUNT; i++) { b_array[i] = 0.0f; } }
	}

	/* 修改指定通道 */
	k_array[channel] = k;
	b_array[channel] = b;

	/* 转换为字符串并保存 */
	{
		char k_str[256], b_str[256];
		FloatArrayToString(k_array, ADC_CH_VOLTAGE_COUNT, k_str, sizeof(k_str));
		FloatArrayToString(b_array, ADC_CH_VOLTAGE_COUNT, b_str, sizeof(b_str));

		err = ef_set_and_save_env("vs_k", k_str);
		if (err == EF_NO_ERR)
		{
			err = ef_set_and_save_env("vs_b", b_str);
		}
	}

	if (err == EF_NO_ERR)
	{
		shell_output("Set vs[%d] k=%.6f, b=%.6f and saved!\r\n", channel, (double)k, (double)b);
	}
	else
	{
		shell_output("Set failed! Error: %d\r\n", (int)err);
	}
}

// env_set_cur <0-11> <k> <b>：设置电流通道标定
static void env_set_cur_handle(uint8_t argc, char **argv)
{
	float k_array[ADC_CH_CURRENT_COUNT];
	float b_array[ADC_CH_CURRENT_COUNT];
	int channel;
	float k, b;
	EfErrCode err;
	int i;

	if (argc != 3)
	{
		shell_output("Usage: env_set_cur <0-11> <k> <b>\r\n");
		return;
	}

	channel = atoi(argv[0]);
	k = (float)atof(argv[1]);
	b = (float)atof(argv[2]);

	if (channel < 0 || channel >= ADC_CH_CURRENT_COUNT)
	{
		shell_output("Invalid channel! (0-11)\r\n");
		return;
	}

	/* 读取现有值或使用默认值 */
	{
		const char *value = ef_get_env("cur_k");
		if (value) { StringToFloatArray(value, k_array, ADC_CH_CURRENT_COUNT); }
		else       { for (i = 0; i < ADC_CH_CURRENT_COUNT; i++) { k_array[i] = 1.0f; } }
	}
	{
		const char *value = ef_get_env("cur_b");
		if (value) { StringToFloatArray(value, b_array, ADC_CH_CURRENT_COUNT); }
		else       { for (i = 0; i < ADC_CH_CURRENT_COUNT; i++) { b_array[i] = 0.0f; } }
	}

	/* 修改指定通道 */
	k_array[channel] = k;
	b_array[channel] = b;

	/* 转换为字符串并保存 */
	{
		char k_str[256], b_str[256];
		FloatArrayToString(k_array, ADC_CH_CURRENT_COUNT, k_str, sizeof(k_str));
		FloatArrayToString(b_array, ADC_CH_CURRENT_COUNT, b_str, sizeof(b_str));

		err = ef_set_and_save_env("cur_k", k_str);
		if (err == EF_NO_ERR)
		{
			err = ef_set_and_save_env("cur_b", b_str);
		}
	}

	if (err == EF_NO_ERR)
	{
		shell_output("Set cur[%d] k=%.6f, b=%.6f and saved!\r\n", channel, (double)k, (double)b);
	}
	else
	{
		shell_output("Set failed! Error: %d\r\n", (int)err);
	}
}

// env_set_temp <0-1> <k> <b>：设置温度通道标定
static void env_set_temp_handle(uint8_t argc, char **argv)
{
	float k_array[ADC_CH_TEMP_COUNT];
	float b_array[ADC_CH_TEMP_COUNT];
	int channel;
	float k, b;
	EfErrCode err;
	int i;

	if (argc != 3)
	{
		shell_output("Usage: env_set_temp <0-1> <k> <b>\r\n");
		return;
	}

	channel = atoi(argv[0]);
	k = (float)atof(argv[1]);
	b = (float)atof(argv[2]);

	if (channel < 0 || channel >= ADC_CH_TEMP_COUNT)
	{
		shell_output("Invalid channel! (0-1)\r\n");
		return;
	}

	/* 读取现有值或使用默认值 */
	{
		const char *value = ef_get_env("temp_k");
		if (value) { StringToFloatArray(value, k_array, ADC_CH_TEMP_COUNT); }
		else       { for (i = 0; i < ADC_CH_TEMP_COUNT; i++) { k_array[i] = 1.0f; } }
	}
	{
		const char *value = ef_get_env("temp_b");
		if (value) { StringToFloatArray(value, b_array, ADC_CH_TEMP_COUNT); }
		else       { for (i = 0; i < ADC_CH_TEMP_COUNT; i++) { b_array[i] = 0.0f; } }
	}

	/* 修改指定通道 */
	k_array[channel] = k;
	b_array[channel] = b;

	/* 转换为字符串并保存 */
	{
		char k_str[256], b_str[256];
		FloatArrayToString(k_array, ADC_CH_TEMP_COUNT, k_str, sizeof(k_str));
		FloatArrayToString(b_array, ADC_CH_TEMP_COUNT, b_str, sizeof(b_str));

		err = ef_set_and_save_env("temp_k", k_str);
		if (err == EF_NO_ERR)
		{
			err = ef_set_and_save_env("temp_b", b_str);
		}
	}

	if (err == EF_NO_ERR)
	{
		shell_output("Set temp[%d] k=%.6f, b=%.6f and saved!\r\n", channel, (double)k, (double)b);
	}
	else
	{
		shell_output("Set failed! Error: %d\r\n", (int)err);
	}
}

// env_set_can_addr <addr>：设置 CAN 节点地址（重启生效）
static void env_set_can_addr_handle(uint8_t argc, char **argv)
{
	char buffer[8];
	int addr;
	EfErrCode err;

	if (argc != 1)
	{
		shell_output("Usage: env_set_can_addr <addr>\r\n");
		return;
	}

	addr = atoi(argv[0]);

	if (addr < 0 || addr > 127)
	{
		shell_output("Invalid address! (0-127)\r\n");
		return;
	}

	/* 更新内存中的值 */
	g_env_config.can_node_addr = (uint8_t)addr;

	/* 保存到Flash */
	snprintf(buffer, sizeof(buffer), "%d", addr);
	err = ef_set_and_save_env("can_node_addr", buffer);

	if (err == EF_NO_ERR)
	{
		shell_output("Set can_node_addr = %d and saved! (Reboot to take effect)\r\n", addr);
	}
	else
	{
		shell_output("Set failed! Error: %d\r\n", (int)err);
	}
}

// env_set_print_adc <1|0>：设置是否打印 ADC 数据（仅改内存，立即生效）
static void env_set_print_adc_handle(uint8_t argc, char **argv)
{
	int enable;

	if (argc != 1)
	{
		shell_output("Usage: env_set_print_adc <1|0>\r\n");
		return;
	}

	enable = atoi(argv[0]);

	if (enable != 0 && enable != 1)
	{
		shell_output("Invalid value! (0 or 1)\r\n");
		return;
	}

	/* 更新内存中的值（不保存到 flash，与原实现一致） */
	g_env_config.print_adc_data = (uint8_t)enable;

	shell_output("Set print_adc_data = %d (Takes effect immediately)\r\n", enable);
}

// adc_print：打印 ADC 采样数据（含 k/b 校准）
static void adc_print_handle(uint8_t argc, char **argv)
{
	ADC_Data_t *adc_data_ptr;
	ResultData_t result_data;
	int i;

	(void)argc;
	(void)argv;

	shell_output("=== ADC Data ===\r\n");

	/* 获取ADC数据并应用校准 */
	adc_data_ptr = DataProcess_GetData();

	/* 应用k/b校准公式: 真实值 = ADC值 * k + b */
	for (i = 0; i < ADC_CH_VOLTAGE_COUNT; i++)
	{
		result_data.voltage[i] = adc_data_ptr->vs_result[i] * g_env_config.vs_k[i] + g_env_config.vs_b[i];
	}
	for (i = 0; i < ADC_CH_CURRENT_COUNT; i++)
	{
		result_data.current[i] = adc_data_ptr->cur_result[i] * g_env_config.cur_k[i] + g_env_config.cur_b[i];
	}
	for (i = 0; i < ADC_CH_TEMP_COUNT; i++)
	{
		result_data.temperature[i] = adc_data_ptr->temp_result[i] * g_env_config.temp_k[i] + g_env_config.temp_b[i];
	}

	/* 打印电压数据 */
	shell_output("Voltage (VS0-VS11):\r\n");
	for (i = 0; i < ADC_CH_VOLTAGE_COUNT; i++)
	{
		shell_output("  VS%d: %.6f\r\n", i, (double)result_data.voltage[i]);
	}

	/* 打印电流数据 */
	shell_output("Current (CUR0-CUR11):\r\n");
	for (i = 0; i < ADC_CH_CURRENT_COUNT; i++)
	{
		shell_output("  CUR%d: %.6f\r\n", i, (double)result_data.current[i]);
	}

	/* 打印温度数据 */
	shell_output("Temperature (TEMP0-TEMP1):\r\n");
	for (i = 0; i < ADC_CH_TEMP_COUNT; i++)
	{
		shell_output("  TEMP%d: %.6f\r\n", i, (double)result_data.temperature[i]);
	}
}

/*========================= 参数批量设置命令 ============================*/

// reset_all_env：所有 env 参数恢复出厂默认值（内存+Flash 同步，k/b 立即生效，CAN 地址重启生效）
static void reset_all_env_handle(uint8_t argc, char **argv)
{
	(void)argc;
	(void)argv;

	EnvParameter_ResetAll();

	shell_output("All env reset to factory defaults and saved!\r\n"
	             "  System will reboot in 5 seconds...\r\n");
}

// set_all 辅助：把 count 个通道的 k/b 全部设为同一值并保存到 env
static bool set_all_kb(const char *k_key, const char *b_key,
                       float *k_arr, float *b_arr, int count,
                       uint8_t argc, char **argv, const char *usage)
{
	float k, b;
	EfErrCode err;
	int i;

	if (argc != 2)
	{
		shell_output("Usage: %s\r\n", usage);
		return false;
	}

	k = (float)atof(argv[0]);
	b = (float)atof(argv[1]);

	for (i = 0; i < count; i++)
	{
		k_arr[i] = k;
		b_arr[i] = b;
	}

	{
		char k_str[256], b_str[256];
		FloatArrayToString(k_arr, count, k_str, sizeof(k_str));
		FloatArrayToString(b_arr, count, b_str, sizeof(b_str));

		err = ef_set_and_save_env(k_key, k_str);
		if (err == EF_NO_ERR)
		{
			err = ef_set_and_save_env(b_key, b_str);
		}
	}

	if (err != EF_NO_ERR)
	{
		shell_output("Set failed! Error: %d\r\n", (int)err);
		return false;
	}
	return true;
}

// set_all_v <k> <b>：12 路电压通道统一设 k/b
static void set_all_v_handle(uint8_t argc, char **argv)
{
	if (!set_all_kb("vs_k", "vs_b", g_env_config.vs_k, g_env_config.vs_b,
	                ADC_CH_VOLTAGE_COUNT, argc, argv, "set_all_v <k> <b>"))
	{
		return;
	}
	shell_output("Set ALL vs[0-11] k=%.6f, b=%.6f and saved!\r\n",
	             (double)g_env_config.vs_k[0], (double)g_env_config.vs_b[0]);
}

// set_all_c <k> <b>：12 路电流通道统一设 k/b
static void set_all_c_handle(uint8_t argc, char **argv)
{
	if (!set_all_kb("cur_k", "cur_b", g_env_config.cur_k, g_env_config.cur_b,
	                ADC_CH_CURRENT_COUNT, argc, argv, "set_all_c <k> <b>"))
	{
		return;
	}
	shell_output("Set ALL cur[0-11] k=%.6f, b=%.6f and saved!\r\n",
	             (double)g_env_config.cur_k[0], (double)g_env_config.cur_b[0]);
}

// set_all_t <k> <b>：2 路温度通道统一设 k/b
static void set_all_t_handle(uint8_t argc, char **argv)
{
	if (!set_all_kb("temp_k", "temp_b", g_env_config.temp_k, g_env_config.temp_b,
	                ADC_CH_TEMP_COUNT, argc, argv, "set_all_t <k> <b>"))
	{
		return;
	}
	shell_output("Set ALL temp[0-1] k=%.6f, b=%.6f and saved!\r\n",
	             (double)g_env_config.temp_k[0], (double)g_env_config.temp_b[0]);
}

// set_can_send_f <sec>：设置 CAN 发送周期（秒，默认 1；立即生效并持久化）
static void set_can_send_f_handle(uint8_t argc, char **argv)
{
	char buffer[8];
	int period;
	EfErrCode err;

	if (argc != 1)
	{
		shell_output("Usage: set_can_send_f <sec> (1-3600)\r\n");
		return;
	}

	period = atoi(argv[0]);
	if (period < 1 || period > 3600)
	{
		shell_output("Invalid period! (1-3600)\r\n");
		return;
	}

	/* 更新内存中的值（data_process 下一周期即按新频率发送） */
	g_env_config.can_send_period = (uint16_t)period;

	/* 保存到 Flash */
	snprintf(buffer, sizeof(buffer), "%d", period);
	err = ef_set_and_save_env("can_send_period", buffer);

	if (err == EF_NO_ERR)
	{
		shell_output("Set CAN send period = %d s and saved! (Takes effect immediately)\r\n", period);
	}
	else
	{
		shell_output("Set failed! Error: %d\r\n", (int)err);
	}
}
