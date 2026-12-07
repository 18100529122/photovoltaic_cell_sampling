/**
 * @file     queue.c
 * @brief    queue初始化实现（环形缓冲区：实现 static 封装，对外经实例函数指针调用）
 */

/*========================= 头文件包含 (Includes) ==========================*/
#include "c_queue.h"

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
/*========================= 宏定义 (Macros) ================================*/

/*========================= 类型定义 (Typedefs) ============================*/

/*========================= 全局变量 (Global Variables) ====================*/

/*========================= 静态变量 (Static Variables) ====================*/

/*========================= 静态函数声明 (Static Function Declarations) ====*/
static void queue_init_impl(CircularBuffer *cb, int size);
static bool queue_is_empty(CircularBuffer *cb);
static bool queue_is_full(CircularBuffer *cb);
static bool queue_enqueue(CircularBuffer *cb, int value);
static bool queue_dequeue(CircularBuffer *cb, int *value);
static void queue_print(CircularBuffer *cb);
static void queue_free(CircularBuffer *cb);

/*========================= 函数实现 (Function Definitions) ================*/

/**
 * @brief 初始化环形缓冲区（分配内存 + 装配函数指针表，实例使用前必须最先调用）
 * @note  唯一公开入口；之后统一通过实例调用：cb->enqueue(&q, x) 等
 */
void queue_init(CircularBuffer *cb, int size)
{
	queue_init_impl(cb, size);

	// 装配函数指针表
	cb->init     = queue_init_impl;
	cb->is_empty = queue_is_empty;
	cb->is_full  = queue_is_full;
	cb->enqueue  = queue_enqueue;
	cb->dequeue  = queue_dequeue;
	cb->print    = queue_print;
	cb->free     = queue_free;
}

// 初始化数据区（queue_init 内部调用；经 cb->init(...) 可重复调用清空缓冲区）
static void queue_init_impl(CircularBuffer *cb, int size)
{
	if (cb->buffer != NULL)     // 重复 init 时先释放旧内存，防泄漏
	{
		free(cb->buffer);
		cb->buffer = NULL;
	}
	cb->buffer = (int *)malloc(size * sizeof(int));
	cb->size   = size;
	cb->head   = 0;
	cb->tail   = 0;
}

// 判断缓冲区是否为空
static bool queue_is_empty(CircularBuffer *cb)
{
	return cb->head == cb->tail;
}

// 判断缓冲区是否已满
static bool queue_is_full(CircularBuffer *cb)
{
	return (cb->tail + 1) % cb->size == cb->head;
}

// 向缓冲区写入数据
static bool queue_enqueue(CircularBuffer *cb, int value)
{
	if (queue_is_full(cb))
	{
		// printf("buffer full, cannot enqueue %d\n", value);
		return false;
	}
	cb->buffer[cb->tail] = value;
	cb->tail = (cb->tail + 1) % cb->size;  // 循环移动 tail 指针
	return true;
}

// 从缓冲区读取数据
static bool queue_dequeue(CircularBuffer *cb, int *value)
{
	if (queue_is_empty(cb))
	{
		// printf("buffer empty, cannot dequeue data\n");
		return false;
	}
	*value = cb->buffer[cb->head];
	cb->head = (cb->head + 1) % cb->size;  // 循环移动 head 指针
	return true;
}

// 打印缓冲区内容（调试用）
static void queue_print(CircularBuffer *cb)
{
	if (queue_is_empty(cb))
	{
		printf("buffer empty\n");
		return;
	}
	printf("buffer content: ");
	int i = cb->head;
	while (i != cb->tail)
	{
		printf("%d ", cb->buffer[i]);
		i = (i + 1) % cb->size;
	}
	printf("\n");
}

// 释放缓冲区
static void queue_free(CircularBuffer *cb)
{
	free(cb->buffer);
}

/**
 * @brief 队列自测（MIDDLEWARE_DEBUG 用）
 */
int queue_test(void)
{
	CircularBuffer cb;
	int value;

	queue_init(&cb, 5);

	// 写入数据
	cb.enqueue(&cb, 10);
	cb.enqueue(&cb, 20);
	cb.enqueue(&cb, 30);
	cb.enqueue(&cb, 40);
	cb.print(&cb);

	// 读取数据
	cb.dequeue(&cb, &value);
	printf("dequeue: %d\n", value);
	cb.print(&cb);

	// 写入更多数据（测回绕）
	cb.enqueue(&cb, 50);
	cb.enqueue(&cb, 60);
	cb.print(&cb);

	// 继续读取
	cb.dequeue(&cb, &value);
	printf("dequeue: %d\n", value);
	cb.print(&cb);

	// 释放内存
	cb.free(&cb);

	return 0;
}
