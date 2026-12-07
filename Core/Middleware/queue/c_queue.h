#ifndef __C_QUEUE_H
#define __C_QUEUE_H

/**
 * @file     c_queue.h
 * @brief    queue头文件（环形缓冲区：实现 static 封装在 .c 内，经实例函数指针调用）
 * @note     先调用 queue_init() 装配实例（分配内存 + 装配函数指针表），
 *           之后统一用 cb->xxx(&cb, ...) / q.xxx(&q, ...) 调用
 */
/*========================= 头文件包含 (Includes) ==========================*/
#include "main.h"
#include <stdbool.h>

/*========================= 宏定义 (Macros) ================================*/

/*========================= 类型定义 (Typedefs) ============================*/
// 定义环形缓冲区结构体（含功能接口表）
// 注意：结构体内部自引用必须用 struct CircularBuffer（tag 在大括号内即可用；
// typedef 名 CircularBuffer 要到声明结尾才生效，括号内直接写会报 unknown type name）
typedef struct CircularBuffer
{
	// 数据区
	int *buffer;  // 缓冲区数组
	int  head;	  // 读取位置
	int  tail;	  // 写入位置
	int  size;	  // 缓冲区容量（实际可存 size-1 个元素，1 个用于区分空/满）

	// 函数指针
	void (*init)(struct CircularBuffer *cb, int size);      // 重新初始化（清空数据，可重复调用）
	bool (*is_empty)(struct CircularBuffer *cb);            // 判空
	bool (*is_full)(struct CircularBuffer *cb);             // 判满
	bool (*enqueue)(struct CircularBuffer *cb, int value);  // 入队
	bool (*dequeue)(struct CircularBuffer *cb, int *value); // 出队
	void (*print)(struct CircularBuffer *cb);               // 打印内容（调试用）
	void (*free)(struct CircularBuffer *cb);                // 释放内存
} CircularBuffer;

/*========================= 全局变量 (Global Variables) ====================*/

/*========================= 函数声明 (Function Declarations) ===============*/

/**
 * @brief 初始化环形缓冲区（分配内存 + 装配函数指针表，实例使用前必须最先调用）
 * @param cb:   实例指针
 * @param size: 缓冲区容量（元素个数）
 */
void queue_init(CircularBuffer *cb, int size);

/**
 * @brief 队列自测（MIDDLEWARE_DEBUG 用）
 */
int queue_test(void);

#endif /* __C_QUEUE_H */
