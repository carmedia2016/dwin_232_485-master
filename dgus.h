#pragma once
/**
 * @file dgus.h
 * @author Barry Carter
 * @date 01 Jan 2021
 * @brief DGUS II LCD驱动
 *
 */
#include "dgus_reg.h"
#include "dgus_util.h"
#include "dgus_config.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 从dgus_packet_recv()收到的"OK"确认数据包
 */
#define PACKET_OK -1

/**
 * @brief 当固件未启用ACK（OK数据包）时设置
 */
#define ACK_MODE_OK_DISABLED 0
/**
 * @brief 发送时等待OK数据包
 */
#define ACK_MODE_OK_WAIT     1


/* 收到数据包的回调 */
/**
 * @brief 数据包解析处理程序。当收到有效数据包时，调用此回调
 */
typedef void (*packet_handler_cb)(char *data, uint8_t cmd, uint8_t len, uint16_t addr, uint8_t bytelen);

/**
 * @brief 从USART接收单个字符
 */
typedef char (*ser_recv_handler_cb)();

/**
 * @brief 发送处理程序。在Arduino等平台上，这可能是SERIALx.write(p, sz)
 */
typedef void (*ser_send_handler_cb)(const char *data, size_t len);

/**
 * @brief 可用的串行数据字节数。对于像Arduino这样有后台缓冲区的设备，这可能>1。大多数其他设备将逐个返回字节
 */
typedef uint8_t (*ser_available_handler_cb)();


/**
 * @brief 数据包的不透明引用
 */
typedef struct dgus_packet dgus_packet;

/**
 * @brief 初始化DGUS LCD接口
 * 
 * 回调允许平台独立性。
 * 在Arduino类平台上，avail将是"SerialPort.available()"
 * 
 * @param avail ser_available_handler_cb回调，用于获取可用字节数
 * @param recv 从串口接收字节的函数
 * @param send 通过串口发送字节的函数
 * @param packet_handler 当LCD发送数据包需要处理时调用的函数
 */
void dgus_init(ser_available_handler_cb avail, ser_recv_handler_cb recv, ser_send_handler_cb send,
               packet_handler_cb packet_handler);

/**
 * @brief 从串口接收并处理数据
 * 在主循环中调用此函数
 * 
 * @return int 返回<1表示错误，0表示无数据
 */
int dgus_recv_data();

/**
 * @brief 以8位格式向发送缓冲区添加len字节
 * 
 * @param p #dgus_packet 数据包
 * @param data 要写入的数据
 * @param len 要写入的数据字节长度
 */
void buffer_u8(dgus_packet *p, uint8_t *data, size_t len);

/**
 * @brief 以16位格式向发送缓冲区添加len字节
 * 
 * @param p #dgus_packet 数据包
 * @param data 要写入的数据
 * @param len 要写入的数据字节长度
 */
void buffer_u16(dgus_packet *p, uint16_t *data, size_t len);

/**
 * @brief 以2字格式向发送缓冲区添加len字节
 * 
 * @param p #dgus_packet 数据包
 * @param data 要写入的数据
 * @param len 要写入的数据字节长度
 */
void buffer_u32(dgus_packet *p, uint32_t *data, size_t len);

/**
 * @brief 以8位格式向发送缓冲区添加1个32位数据
 * 
 * @param p #dgus_packet 数据包
 * @param data 要写入的数据
 */
void buffer_u32_1(dgus_packet *p, uint32_t data);

/**
 * @brief 在缓冲区中的位置n写入8位数据
 * 
 * @param p #dgus_packet 数据包
 * @param offset 在缓冲区中写入的位置
 * @param data 要写入的数据
 * @param len 要写入的数据字节长度
 */
void dgus_packet_set_data(dgus_packet *p, uint8_t offset, uint8_t *data, uint8_t len);

/**
 * @brief 使用写命令实际发送数据包p
 * 
 * @param cmd 命令类型，如DGUS_CMD_VAR_W
 * @param p 数据包句柄
 * @return 响应，如#DGUS_TIMEOUT
 */
DGUS_RETURN send_data(enum command cmd, dgus_packet *p);

/* 变量命令 */
/* 请求变量并立即返回。
 * 您自己的处理程序实现应直接处理数据
 */

/**
 * @brief 异步请求变量，由您自己读取响应
 * 
 * @param addr 要读取的VAR地址
 * @param len 要读取的字节数
 * @return 响应，如#DGUS_TIMEOUT
 */
DGUS_RETURN dgus_request_var(uint16_t addr, uint8_t len);

/**
 * @brief 在地址@p addr读取@p len字节到@p buf
 * 
 * @param addr 变量地址
 * @param buf 接收数据的缓冲区
 * @param len 要读取的字节数
 * @return 响应，如#DGUS_TIMEOUT
 */
DGUS_RETURN dgus_get_var(uint16_t addr, uint8_t *buf, uint8_t len);

/**
 * @brief 将@p data变量设置到DGUS上的@p addr
 * 
 * @param addr VAR数据的地址，以字（u16）格式
 * @param data 要发送的数据
 * @return 响应，如#DGUS_TIMEOUT
 */
DGUS_RETURN dgus_set_var(uint16_t addr, uint32_t data);

/**
 * @brief 从设备获取@p len个8位字节。不应用任何编码
 * 
 * @param addr 变量地址
 * @param buf 接收数据的缓冲区
 * @param len 要读取的字节数
 * @return 响应，如#DGUS_TIMEOUT
 */
DGUS_RETURN dgus_get_var8(uint16_t addr, uint8_t *buf, uint8_t len);

/**
 * @brief 向设备设置@p len个8位字节。不应用任何编码
 * 
 * @param addr 变量地址
 * @param data 要发送的数据
 * @param len 数据长度
 * @return 响应，如#DGUS_TIMEOUT
 */
DGUS_RETURN dgus_set_var8(uint16_t addr, uint8_t *data, uint8_t len);

/**
 * @brief 手动初始化数据包发送缓冲区
 * 
 * @return dgus_packet* 数据包缓冲区的不透明指针
 */
dgus_packet *dgus_packet_init();



/* 内部实用程序 */
/**
 * @brief 覆盖数据包当前长度
 * 
 * @param p 数据包指针
 * @param len 新的长度
 */
void dgus_packet_set_len(dgus_packet *p, uint8_t len);

/**
 * @brief 获取当前数据接收缓冲区的指针
 * 
 * @return uint8_t* 接收缓冲区指针
 */
uint8_t *dgus_packet_get_recv_buffer();

/**
 * @brief 等待OK返回或数据到达
 * 
 * @return uint8_t 等待结果
 */
uint8_t _polling_wait();

/**
 * @brief 轮询并读取16位返回值
 * 
 * @param buf 接收数据的缓冲区
 * @param len 数据长度
 * @return 响应，如#DGUS_TIMEOUT
 */
DGUS_RETURN _polling_read_16(uint8_t *buf, uint8_t len);

/**
 * @brief 在配置的命令区域设置数据
 * @warning 在此处写入非常危险
 * 
 * @param addr 命令地址
 * @param data 要写入的数据
 * @param len 数据长度
 * @return 响应，如#DGUS_TIMEOUT
 */
DGUS_RETURN dgus_set_cmd(uint16_t addr, uint8_t *data, uint8_t len);

/**
 * @brief 从命令寄存器获取数据
 * 
 * @param addr 命令地址
 * @param data 接收数据的缓冲区
 * @param len 要读取的数据长度
 * @return 响应，如#DGUS_TIMEOUT
 */
DGUS_RETURN dgus_get_cmd(uint16_t addr, uint8_t *data, uint8_t len);


#ifdef __cplusplus
};
#endif
