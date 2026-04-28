/**
 * @file serial_config.c
 * @brief 串口通信配置实现
 * @date 2025年12月22日
 * 
 * 实现串口配置的参数解析和验证功能
 */

#include "serial_config.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <getopt.h>

// 支持的波特率列表
static const int supported_baudrates[] = {
    9600, 19200, 38400, 57600, 115200, 
    230400, 460800, 500000, 576000, 921600,
    1000000, 1152000, 1500000, 2000000, 
    2500000, 3000000, 3500000, 4000000
};
static const int baudrate_count = sizeof(supported_baudrates) / sizeof(supported_baudrates[0]);

/**
 * @brief 打印程序使用说明
 * @param program_name 程序名称
 */
void print_usage(const char *program_name) {
    printf("使用说明: %s [选项]\n", program_name);
    printf("选项:\n");
    printf("  -d, --device <路径>      串口设备路径 (默认: /dev/ttyCH343USB0)\n");
    printf("  -m, --mode <模式>        通信模式: rs232, rs485, auto (默认: rs232)\n");
    printf("  -b, --baudrate <速率>    波特率 (默认: 115200)\n");
    printf("  -c, --config <文件>      从配置文件读取参数\n");
    printf("  -h, --help               显示此帮助信息\n");
    printf("\n示例:\n");
    printf("  %s -d /dev/ttyUSB0 -m rs485 -b 9600\n", program_name);
    printf("  %s -c config.txt\n", program_name);
    printf("  %s --help\n", program_name);
}

/**
 * @brief 打印当前配置
 * @param config 配置结构体指针
 */
void print_config(const serial_config_t *config) {
    printf("当前串口配置:\n");
    printf("  设备路径: %s\n", config->device_path);
    printf("  通信模式: %s\n", 
           config->mode == SERIAL_MODE_RS232 ? "RS232" :
           config->mode == SERIAL_MODE_RS485 ? "RS485" : "自动检测");
    printf("  波特率: %d bps\n", config->baudrate);
    printf("  数据位: %d\n", config->data_bits);
    printf("  停止位: %d\n", config->stop_bits);
    printf("  校验位: %s\n", 
           config->parity == 0 ? "无" :
           config->parity == 1 ? "奇校验" : "偶校验");
    printf("  流控: %s\n", 
           config->flow_control == 0 ? "无" :
           config->flow_control == 1 ? "XON/XOFF" : "RTS/CTS");
    if (config->mode == SERIAL_MODE_RS485) {
        printf("  RS485方向控制引脚: %d\n", config->rs485_direction_pin);
        printf("  RS485方向切换延迟: %d 微秒\n", config->rs485_direction_delay);
    }
    printf("  超时时间: %d 毫秒\n", config->timeout_ms);
}

/**
 * @brief 验证波特率是否支持
 * @param baudrate 波特率值
 * @return 1-支持，0-不支持
 */
static int is_baudrate_supported(int baudrate) {
    for (int i = 0; i < baudrate_count; i++) {
        if (supported_baudrates[i] == baudrate) {
            return 1;
        }
    }
    return 0;
}

/**
 * @brief 验证配置参数
 * @param config 配置结构体指针
 * @return 0-有效，-1-无效
 */
int validate_config(const serial_config_t *config) {
    if (!config) {
        fprintf(stderr, "配置结构体为空\n");
        return -1;
    }

    if (strlen(config->device_path) == 0) {
        fprintf(stderr, "串口设备路径不能为空\n");
        return -1;
    }

    if (config->mode < SERIAL_MODE_RS232 || config->mode > SERIAL_MODE_AUTO) {
        fprintf(stderr, "无效的通信模式: %d\n", config->mode);
        return -1;
    }

    if (!is_baudrate_supported(config->baudrate)) {
        fprintf(stderr, "不支持的波特率: %d\n", config->baudrate);
        fprintf(stderr, "支持的波特率: ");
        for (int i = 0; i < baudrate_count; i++) {
            printf("%d ", supported_baudrates[i]);
        }
        printf("\n");
        return -1;
    }

    if (config->data_bits < 5 || config->data_bits > 8) {
        fprintf(stderr, "数据位必须在5-8之间: %d\n", config->data_bits);
        return -1;
    }

    if (config->stop_bits < 1 || config->stop_bits > 2) {
        fprintf(stderr, "停止位必须在1-2之间: %d\n", config->stop_bits);
        return -1;
    }

    if (config->parity < 0 || config->parity > 2) {
        fprintf(stderr, "校验位无效: %d\n", config->parity);
        return -1;
    }

    if (config->flow_control < 0 || config->flow_control > 2) {
        fprintf(stderr, "流控设置无效: %d\n", config->flow_control);
        return -1;
    }

    if (config->timeout_ms <= 0) {
        fprintf(stderr, "超时时间必须大于0: %d\n", config->timeout_ms);
        return -1;
    }

    return 0;
}

/**
 * @brief 解析命令行参数
 * @param argc 参数数量
 * @param argv 参数数组
 * @param config 配置结构体指针
 * @return 0-成功，-1-失败
 */
int parse_arguments(int argc, char *argv[], serial_config_t *config) {
    if (!config) {
        return -1;
    }

    // 设置默认配置
    strcpy(config->device_path, "/dev/ttyCH343USB0");
    config->mode = SERIAL_MODE_RS232;
    config->baudrate = 115200;
    config->data_bits = 8;
    config->stop_bits = 1;
    config->parity = 0;
    config->flow_control = 0;
    config->rs485_direction_pin = -1;
    config->rs485_direction_delay = 100;
    config->timeout_ms = 1000;

    static struct option long_options[] = {
        {"device", required_argument, 0, 'd'},
        {"mode", required_argument, 0, 'm'},
        {"baudrate", required_argument, 0, 'b'},
        {"config", required_argument, 0, 'c'},
        {"help", no_argument, 0, 'h'},
        {0, 0, 0, 0}
    };

    int opt;
    while ((opt = getopt_long(argc, argv, "d:m:b:c:h", long_options, NULL)) != -1) {
        switch (opt) {
            case 'd':
                strncpy(config->device_path, optarg, sizeof(config->device_path) - 1);
                config->device_path[sizeof(config->device_path) - 1] = '\0';
                break;
            
            case 'm':
                if (strcmp(optarg, "rs232") == 0) {
                    config->mode = SERIAL_MODE_RS232;
                } else if (strcmp(optarg, "rs485") == 0) {
                    config->mode = SERIAL_MODE_RS485;
                    // RS485模式默认使用硬件流控
                    if (config->flow_control == 0) {
                        config->flow_control = 2; // RTS/CTS
                    }
                } else if (strcmp(optarg, "auto") == 0) {
                    config->mode = SERIAL_MODE_AUTO;
                } else {
                    fprintf(stderr, "无效的通信模式: %s\n", optarg);
                    return -1;
                }
                break;
            
            case 'b':
                config->baudrate = atoi(optarg);
                break;
            
            case 'c':
                // TODO: 从配置文件读取
                fprintf(stderr, "配置文件功能暂未实现\n");
                return -1;
            
            case 'h':
                print_usage(argv[0]);
                exit(0);
            
            default:
                print_usage(argv[0]);
                return -1;
        }
    }

    // 根据通信模式调整默认设置
    if (config->mode == SERIAL_MODE_RS485) {
        // RS485模式默认使用硬件流控
        if (config->flow_control == 0) {
            config->flow_control = 2; // RTS/CTS
        }
    }

    return validate_config(config);
}