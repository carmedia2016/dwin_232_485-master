/**
 * @file serial_config.h
 * @brief 串口通信配置头文件
 * @date 2025年12月22日
 * 
 * 定义串口通信的配置参数和数据结构，支持RS232和RS485模式
 */

#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// 串口通信模式定义
typedef enum {
    SERIAL_MODE_RS232 = 0,    // RS232模式
    SERIAL_MODE_RS485 = 1,    // RS485模式
    SERIAL_MODE_AUTO = 2      // 自动检测模式
} serial_mode_t;

// 串口配置结构体
typedef struct {
    char device_path[256];      // 串口设备路径
    serial_mode_t mode;         // 通信模式
    int baudrate;              // 波特率
    int data_bits;             // 数据位 (5-8)
    int stop_bits;             // 停止位 (1-2)
    int parity;                // 校验位 (0=无, 1=奇, 2=偶)
    int flow_control;          // 流控 (0=无, 1=XON/XOFF, 2=RTS/CTS)
    int rs485_direction_pin;   // RS485方向控制引脚（GPIO编号，-1表示不使用）
    int rs485_direction_delay; // RS485方向切换延迟（微秒）
    int timeout_ms;            // 读写超时时间（毫秒）
} serial_config_t;

// 默认配置
#define DEFAULT_CONFIG { \
    .device_path = "/dev/ttyCH343USB0", \
    .mode = SERIAL_MODE_RS232, \
    .baudrate = 115200, \
    .data_bits = 8, \
    .stop_bits = 1, \
    .parity = 0, \
    .flow_control = 0, \
    .rs485_direction_pin = -1, \
    .rs485_direction_delay = 100, \
    .timeout_ms = 1000 \
}

// 函数声明
int parse_arguments(int argc, char *argv[], serial_config_t *config);
void print_usage(const char *program_name);
void print_config(const serial_config_t *config);
int validate_config(const serial_config_t *config);

#ifdef __cplusplus
}
#endif