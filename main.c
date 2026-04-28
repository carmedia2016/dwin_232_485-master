/**
 * @file main.c
 * @author Barry Carter
 * @date 01 Jan 2021
 * @brief DGUS II LCD驱动RS232通信程序
 *
 * 本程序提供基本的DGUS II LCD通信功能，使用RS232串口通信。
 */
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <time.h>
#include <unistd.h>
#include "simple_serial.h"
#include "dgus.h"
#include "serial_config.h"

#define BAUD 115200 /**< RS232串口波特率 */

// 串口平台实现
static struct sp_port *port; /**< 串口端口句柄 */

/**
 * @brief 数据包接收处理函数
 *
 * 处理从DGUS显示屏接收到的数据包
 *
 * @param data 接收到的数据指针
 * @param cmd 命令类型
 * @param len 数据长度
 * @param addr 数据地址
 * @param bytelen 字节长度
 */
void _a_recv_handler(char *data, uint8_t cmd, uint8_t len, uint16_t addr, uint8_t bytelen)
{
	// 简单的数据处理，可以根据需要扩展
	printf("Received data from DGUS - Addr: 0x%04X, Data: ", addr);
	for (int i = 0; i < bytelen; i++) {
		printf("0x%02X ", (uint8_t)data[i]);
	}
	printf("\n");
}

/**
 * @brief 获取可用的串口数据字节数
 *
 * @return 可用的字节数
 */
uint8_t _serial_bytes_available()
{
	return sp_input_waiting(port);
}

/**
 * @brief 从串口接收一个字节
 *
 * @return 接收到的字节
 */
char _serial_recv_byte()
{
	char c;
	sp_nonblocking_read(port, (void *)&c, 1);
	return c;
}

/**
 * @brief 向串口发送数据
 *
 * @param data 要发送的数据指针
 * @param len 要发送的数据长度（字节）
 */
void _serial_send_data(const char *data, size_t len)
{
	sp_blocking_write(port, data, len, SEND_TIMEOUT);
}

/**
 * @brief 程序主函数
 *
 * 程序入口点，负责初始化串口、DGUS库，并演示各种功能
 *
 * @param argc 命令行参数数量
 * @param argv 命令行参数数组
 * @return 程序退出状态
 */
int main(int argc, char *argv[])
{
	fprintf(stderr, "DGUS Serial Communication Test\n");
	fprintf(stderr, "支持RS232/RS485通信模式\n\n");

	// 解析命令行参数
	serial_config_t config;
	if (parse_arguments(argc, argv, &config) != 0) {
		fprintf(stderr, "参数解析失败\n");
		exit(1);
	}

	// 打印配置信息
	print_config(&config);
	printf("\n");

	int err;
	const char *serial_port = config.device_path;

	fprintf(stderr, "使用串口设备: %s\n", serial_port);

	// 打开串口
	err = sp_get_port_by_name(serial_port, &port);
	if (err == SP_OK)
		err = sp_open(port, SP_MODE_READ_WRITE);
	if (err != SP_OK)
	{
		fprintf(stderr, "无法打开串口设备 %s\n", serial_port);
		exit(2);
	}

	// 根据通信模式配置串口参数
	if (config.mode == SERIAL_MODE_RS485) {
		fprintf(stderr, "配置RS485通信模式\n");
		// RS485模式使用硬件流控
		sp_set_flowcontrol(port, SP_FLOWCONTROL_RTSCTS);
	} else {
		fprintf(stderr, "配置RS232通信模式\n");
		// RS232模式无流控
		sp_set_flowcontrol(port, SP_FLOWCONTROL_NONE);
	}

	// 设置串口参数
	sp_set_baudrate(port, config.baudrate);
	sp_set_bits(port, config.data_bits);
	sp_set_stopbits(port, config.stop_bits);
	sp_set_parity(port, config.parity);
	
	fprintf(stderr, "串口打开成功\n");
	fprintf(stderr, "串口配置: 波特率 %d, %d%c%d\n",
		config.baudrate, config.data_bits,
		config.parity == 0 ? 'N' : (config.parity == 1 ? 'O' : 'E'),
		config.stop_bits);

	// 初始化DGUS库
	dgus_init(_serial_bytes_available, _serial_recv_byte, _serial_send_data, _a_recv_handler);

	// 基本的DGUS通信测试
	fprintf(stderr, "正在测试DGUS通信...\n");

	// 获取当前页面
	uint16_t page = 0;
	if (dgus_get_page(&page) == DGUS_OK) {
		printf("当前页面: %d\n", page);
	}

	// 获取当前亮度
	uint8_t brightness = 0;
	if (dgus_get_brightness(&brightness) == DGUS_OK) {
		printf("当前亮度: %d\n", brightness);
	}

	// 获取系统配置
	dgus_cmd_system_config conf;
	if (dgus_get_system_config(&conf) == DGUS_OK) {
		printf("系统配置获取成功\n");
		printf("  触摸灵敏度: 0x%02X\n", conf.touch_panel_sensitivity_ro);
		printf("  触摸模式: 0x%02X\n", conf.touch_panel_mode_config_ro);
		printf("  屏幕方向: 0x%02X\n", conf.screen_orientation);
	}

	fprintf(stderr, "%s通信测试完成。\n",
		config.mode == SERIAL_MODE_RS485 ? "RS485" : "RS232");

	// 进入循环，等待页面切换
	fprintf(stderr, "\n等待页面切换... (按Ctrl+C退出)\n");
	fprintf(stderr, "使用 %s 模式通信，波特率 %d bps\n",
		config.mode == SERIAL_MODE_RS485 ? "RS485" : "RS232", config.baudrate);
	uint16_t last_page = page;  // 保存当前页面
	uint16_t current_page;
	int poll_count = 0;

	while (1) {
		// 每秒检查一次页面变化
		sleep(1);
		
		// 获取当前页面
		if (dgus_get_page(&current_page) == DGUS_OK) {
			if (current_page != last_page) {
				printf("\n=== 页面切换! ===\n");
				printf("前一页面: %d, 新页面: %d\n", last_page, current_page);
				last_page = current_page;
				
				// 获取新页面的详细信息
				printf("获取页面 %d 详细信息...\n", current_page);
				
				// 获取页面变量（地址0x0014）
				uint16_t page_var = 0;
				if (dgus_get_var(0x0014, (uint8_t*)&page_var, 2) == DGUS_OK) {
					printf("页面变量 (0x0014): 0x%04X (%d)\n", page_var, page_var);
				}
				
				// 获取亮度
				uint8_t brightness = 0;
				if (dgus_get_brightness(&brightness) == DGUS_OK) {
					printf("当前亮度: %d\n", brightness);
				}
				
				// 获取系统配置
				dgus_cmd_system_config conf;
				if (dgus_get_system_config(&conf) == DGUS_OK) {
					printf("系统配置 - 触摸灵敏度: 0x%02X, 触摸模式: 0x%02X, 屏幕方向: 0x%02X\n",
						   conf.touch_panel_sensitivity_ro, conf.touch_panel_mode_config_ro, conf.screen_orientation);
				}
				
				printf("=== 页面 %d 详细信息结束 ===\n\n", current_page);
			}
		} else {
			poll_count++;
			if (poll_count % 10 == 0) {
				printf("轮询页面变化... (页面 %d)\n", last_page);
				poll_count = 0;
			}
		}
	}

	// 关闭串口（实际上不会执行到这里，因为循环是无限的）
	sp_close(port);

	return 0;
}
// #endif