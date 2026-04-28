/**
 * @file simple_serial.h
 * @brief 简单的串口抽象层，替代 libserialport
 * @author Barry Carter
 * @date 01 Jan 2021
 * 
 * 这是一个简化的串口抽象层，用于替代 libserialport 库。
 * 提供基本的串口读写功能。
 */

#pragma once

#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

// 错误码定义
#define SP_OK 0
#define SP_ERR_FAIL -1

// 模式定义
#define SP_MODE_READ_WRITE 0

// 结构体定义
typedef struct sp_port sp_port;

// 简化的串口结构体
struct sp_port {
    int fd;  // 文件描述符
    char *name;
};

/**
 * @brief 根据名称获取串口
 * @param port_name 串口名称
 * @param port_ptr 串口指针的指针
 * @return SP_OK 成功，其他值失败
 */
int sp_get_port_by_name(const char *port_name, sp_port **port_ptr);

/**
 * @brief 打开串口
 * @param port 串口指针
 * @param mode 打开模式
 * @return SP_OK 成功，其他值失败
 */
int sp_open(sp_port *port, int mode);

/**
 * @brief 关闭串口
 * @param port 串口指针
 */
void sp_close(sp_port *port);

/**
 * @brief 设置串口波特率
 * @param port 串口指针
 * @param baudrate 波特率
 * @return SP_OK 成功，其他值失败
 */
int sp_set_baudrate(sp_port *port, int baudrate);

/**
 * @brief 获取等待读取的字节数
 * @param port 串口指针
 * @return 等待读取的字节数
 */
uint8_t sp_input_waiting(sp_port *port);

/**
 * @brief 非阻塞读取数据
 * @param port 串口指针
 * @param buf 数据缓冲区
 * @param count 要读取的字节数
 * @return 实际读取的字节数
 */
int sp_nonblocking_read(sp_port *port, void *buf, size_t count);

/**
 * @brief 阻塞写入数据
 * @param port 串口指针
 * @param data 数据缓冲区
 * @param count 要写入的字节数
 * @param timeout_ms 超时时间（毫秒）
 * @return 实际写入的字节数
 */
int sp_blocking_write(sp_port *port, const void *data, size_t count, unsigned int timeout_ms);

// RS232配置常量
#define SP_BITS_8 8
#define SP_BITS_7 7
#define SP_STOPBITS_1 1
#define SP_STOPBITS_2 2
#define SP_PARITY_NONE 0
#define SP_PARITY_ODD 1
#define SP_PARITY_EVEN 2
#define SP_FLOWCONTROL_NONE 0
#define SP_FLOWCONTROL_XONXOFF 1
#define SP_FLOWCONTROL_RTSCTS 2

/**
 * @brief 设置数据位
 * @param port 串口指针
 * @param bits 数据位数
 * @return SP_OK 成功，其他值失败
 */
int sp_set_bits(sp_port *port, int bits);

/**
 * @brief 设置停止位
 * @param port 串口指针
 * @param stopbits 停止位数
 * @return SP_OK 成功，其他值失败
 */
int sp_set_stopbits(sp_port *port, int stopbits);

/**
 * @brief 设置校验位
 * @param port 串口指针
 * @param parity 校验类型
 * @return SP_OK 成功，其他值失败
 */
int sp_set_parity(sp_port *port, int parity);

/**
 * @brief 设置流控
 * @param port 串口指针
 * @param flowcontrol 流控类型
 * @return SP_OK 成功，其他值失败
 */
int sp_set_flowcontrol(sp_port *port, int flowcontrol);

#ifdef __cplusplus
}
#endif