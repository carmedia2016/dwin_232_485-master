/**
 * @file dgus_lcd.cpp
 * @author Barry Carter
 * @date 01 Jan 2021
 * @brief DGUS II LCD驱动实用工具函数
 */
#include <cstring>
#include <cstddef>
#include <cstdio>
// #include <logger_rte.h>
#include "dgus.h"
#include "rtos.h"

static uint8_t ackMode = ACK_MODE;  /**< ACK模式配置 */

static int handlePacket(char *data, uint8_t cmd, uint8_t len);  /**< 数据包处理函数声明 */

// static void _delay(int ms)
// {
//     // 存储开始时间
//     clock_t start_time = clock();
//
//     // 循环直到达到所需时间
//     while (clock() < start_time + ((CLOCKS_PER_SEC / 1000) * ms))
//         ;
// }

/* 数据包接收回调函数 */
static packet_handler_cb recvHandler;               /**< 数据包处理回调函数 */
static ser_recv_handler_cb serRecvHandlerCb;        /**< 接收单个字节的函数 */
static ser_send_handler_cb serSendHandlerCb;        /**< 发送数据的函数 */
static ser_available_handler_cb availableHandlerCb; /**< 获取可用字节数的函数 */

/* 内部接收缓冲区 */
static uint8_t recvlen;          /**< 接收数据长度 */
static uint8_t recvcmd;          /**< 接收命令 */
static uint8_t recvdata[RECV_BUFFER_SIZE]; /**< 接收缓冲区 */

/**
 * @brief 每个数据包都需要的数据包头
 * 
 * len 包括数据 + 1（用于cmd字节）
 */
typedef struct __attribute__((packed)) dgus_packet_header_t
{
    uint8_t header0;  /**< 数据包头第一个字节 */
    uint8_t header1;  /**< 数据包头第二个字节 */
    uint8_t len;      /**< 数据包长度 */
    uint8_t cmd;      /**< 命令字节 */
} dgus_packet_header; /**< 数据包头结构 */

/**
 * @brief DGUS数据包结构体
 * 
 * 定义了DGUS数据包的完整格式，包括数据包头和数据部分
 */
struct __attribute__((packed)) dgus_packet
{
    dgus_packet_header header;  /**< 数据包头 */
    union Data                 /**< 数据包数据，支持多种数据类型访问 */
    {
        uint8_t cdata[SEND_BUFFER_SIZE];    /**< 8位数据数组 */
        uint16_t sdata[SEND_BUFFER_SIZE / 2];  /**< 16位数据数组 */
        uint32_t ldata[SEND_BUFFER_SIZE / 4];  /**< 32位数据数组 */
    } data;
    uint8_t len;               /**< 数据包长度 */
};

/**
 * @brief VAR命令的数据结构体
 * 
 * 定义了VAR命令的数据格式，包括地址和数据数组
 */
typedef struct __attribute__((packed)) dgus_var_data_t
{
    uint16_t address;  /**< 变量地址 */
    uint16_t data[16];  /**< 数据数组 */
} dgus_var_data; /**< VAR命令的数据结构 */

/**
 * @brief 初始化DGUS LCD接口
 * 
 * 初始化DGUS LCD接口，设置回调函数
 * 
 * @param avail 获取可用字节数的回调函数
 * @param recv 接收单个字节的回调函数
 * @param send 发送数据的回调函数
 * @param packet_handler 数据包处理回调函数
 */
void dgus_init(ser_available_handler_cb avail, ser_recv_handler_cb recv, ser_send_handler_cb send,
               packet_handler_cb packet_handler)
{
    recvHandler = packet_handler;
    serRecvHandlerCb = recv;
    serSendHandlerCb = send;
    availableHandlerCb = avail;
    /* 初始化随机数生成器 */
    //    time_t t;
    //    srand((unsigned) time(&t));
}

/**
 * @brief 准备数据包头
 * 
 * 设置数据包的头部信息，包括头部字节、长度和命令
 * 
 * @param header 数据包头指针
 * @param cmd 命令类型
 * @param len 数据长度
 */
static void prepareHeader(dgus_packet_header *header, uint8_t cmd, uint8_t len)
{
    header->header0 = HEADER0;
    header->header1 = HEADER1;
    header->len = len + 1;
    header->cmd = cmd;
}

/**
 * @brief 轮询等待OK响应
 * 
 * 等待DGUS设备返回OK响应，直到超时
 * 
 * @return 操作结果，如#DGUS_OK或#DGUS_TIMEOUT
 */
static DGUS_RETURN pollingWaitForOk()
{
    // 如果禁用了ACK模式，直接返回成功
    if (ackMode == ACK_MODE_OK_DISABLED)
        return DGUS_OK;

    u32 timer = rtos::ticks() + SEND_TIMEOUT;
    int r = 0;
    while (r <= 0)
    {
        r = dgus_recv_data();
        if (r == PACKET_OK)
        {
            // 收到OK响应
            return DGUS_OK;
        }
        // 超时处理
        rtos::Delay(1);
        if (rtos::ticks() > timer)
        {
            DEBUG_PRINTF("等待OK超时!\n")
            return DGUS_TIMEOUT;
        }
    }
    return DGUS_OK;
}

/**
 * @brief 轮询等待数据
 * 
 * 等待DGUS设备返回数据，直到超时
 * 
 * @return 操作结果，如#DGUS_OK或#DGUS_TIMEOUT
 */
DGUS_RETURN _polling_wait()
{
    u32 timer = rtos::ticks() + SEND_TIMEOUT;
    while (dgus_recv_data() <= 0)
    {
        // 超时处理
        rtos::Delay(1);
        if (rtos::ticks() > timer)
        {
            DEBUG_PRINTF("超时!\n")
            return DGUS_TIMEOUT;
        }
    }
    return DGUS_OK;
}

/**
 * @brief 发送数据包
 * 
 * 发送数据包到DGUS设备，并等待OK响应（如果需要）
 * 
 * @param cmd 命令类型
 * @param p 数据包指针
 * @return 操作结果，如#DGUS_OK或#DGUS_TIMEOUT
 */
DGUS_RETURN send_data(enum command cmd, dgus_packet *p)
{
    prepareHeader(&p->header, (uint8_t)cmd, p->len);
    
    // 打印数据包头部信息 - 使用大写十六进制格式
    for (int i = 0; i < sizeof(p->header); i++)
    {
        DEBUG_PRINTF("%02X ", *((uint8_t *)&p->header + i))
    }

    // 打印数据包数据
    for (int i = 0; i < p->len; i++)
    {
        DEBUG_PRINTF("%02X ", *((uint8_t *)p + i + offsetof(dgus_packet, data)))
    }
    
    // 添加命令说明
    const char* cmd_desc = "";
    switch(cmd) {
        case DGUS_CMD_REG_W: cmd_desc = " - 寄存器写命令"; break;
        case DGUS_CMD_REG_R: cmd_desc = " - 寄存器读命令"; break;
        case DGUS_CMD_VAR_W: cmd_desc = " - 变量写命令"; break;
        case DGUS_CMD_VAR_R: cmd_desc = " - 变量读命令"; break;
        case DGUS_CMD_CURVE_W: cmd_desc = " - 曲线写命令"; break;
        default: cmd_desc = " - 未知命令"; break;
    }
    
    // 根据数据内容提供更详细的说明
    const char* detail_desc = "";
    if (cmd == DGUS_CMD_VAR_R && p->len >= 3) {
        uint16_t addr = (p->data.cdata[1] << 8) | p->data.cdata[0];  // 地址是小端格式
        uint8_t len = p->data.cdata[2];
        
        switch(addr) {
            case 0x0014: detail_desc = " (获取当前页面)"; break;
            case 0x0082: detail_desc = " (获取亮度配置)"; break;
            case 0x0080: detail_desc = " (获取系统配置)"; break;
            case 0x0084: detail_desc = " (设置页面)"; break;
            case 0x0031: detail_desc = " (LED控制)"; break;
            case 0x00A0: detail_desc = " (音乐播放设置)"; break;
            default: 
                if (addr >= 0x1000 && addr <= 0x6FFF) {
                    detail_desc = " (读取用户变量)"; 
                } else if (addr >= 0x7000 && addr <= 0x7FFF) {
                    detail_desc = " (读取文本变量)"; 
                } else if (addr >= 0x8000 && addr <= 0xFFFF) {
                    detail_desc = " (读取图标变量)"; 
                }
                break;
        }
    } else if (cmd == DGUS_CMD_VAR_W && p->len >= 2) {
        uint16_t addr = (p->data.cdata[1] << 8) | p->data.cdata[0];  // 地址是小端格式
        switch(addr) {
            case 0x0084: detail_desc = " (设置页面)"; break;
            case 0x0082: detail_desc = " (设置亮度)"; break;
            case 0x0080: detail_desc = " (设置系统配置)"; break;
            case 0x0031: detail_desc = " (LED控制)"; break;
            case 0x00A0: detail_desc = " (音乐播放)"; break;
            default: 
                if (addr >= 0x1000 && addr <= 0x6FFF) {
                    detail_desc = " (设置用户变量)"; 
                } else if (addr >= 0x7000 && addr <= 0x7FFF) {
                    detail_desc = " (设置文本变量)"; 
                } else if (addr >= 0x8000 && addr <= 0xFFFF) {
                    detail_desc = " (设置图标变量)"; 
                }
                break;
        }
    }
    
    DEBUG_PRINTF("%s%s\n", cmd_desc, detail_desc)
    
    // 发送数据包
    if (serSendHandlerCb)
        serSendHandlerCb((char *)p, sizeof(p->header) + p->len);

    // 如果不是读命令，等待OK响应
    if (cmd != DGUS_CMD_VAR_R && pollingWaitForOk() == DGUS_TIMEOUT)
        return DGUS_TIMEOUT;

    return DGUS_OK;
}

/**
 * @brief 接收和处理数据包
 * 
 * 从串口接收数据，解析数据包，并调用相应的处理函数
 * 
 * @return 操作结果，-1表示错误，0表示无数据，PACKET_OK表示收到OK响应
 */
int dgus_recv_data()
{
    int recv_cnt = 0;
    uint8_t _recv_state = 0;

    if (!availableHandlerCb || !serRecvHandlerCb)
        return -1;
    
    // 等待数据可用，超时50ms
    u32 ntick = rtos::ticks() + 50;
    while (availableHandlerCb() <= 0 && rtos::ticks() < ntick)
    {
        rtos::Delay(1);
    }
    
    rtos::Delay(5);
    
    // 处理所有可用数据
    while (availableHandlerCb())
    {
        uint8_t d = serRecvHandlerCb();

        switch (_recv_state)
        {
            case 0: // 等待第一个头字节
                memset(recvdata, 0, sizeof(recvdata));
                recvlen = 0;
                recvcmd = 0;
                if (d != HEADER0)
                {
                    return -1;
                }
                _recv_state = 1;
                break;
            
            case 1: // 等待第二个头字节
                // 匹配第二个头字节或OK消息的0
                if (d != HEADER1 && d != 0)
                {
                    return -1;
                }
                _recv_state = 2;
                break;
            
            case 2: // 接收长度
                recvlen = d;
                _recv_state = 3;
                break;
            
            case 3: // 接收命令字节
                recvcmd = d;
                _recv_state = 4;
                break;
            
            case 4: // 接收数据
                recvdata[recv_cnt] = d;
                recv_cnt++;
                if (recv_cnt >= recvlen - 1)
                {
                    // 数据包接收完成，处理数据包
                    int res = handlePacket((char *)recvdata, recvcmd, recvlen - 1);
                    return res;
                }
                break;
        }
    }

    return 0;
}

/**
 * @brief 向输出缓冲区添加8位变量
 * 
 * 将n个8位变量添加到数据包的输出缓冲区末尾
 * 
 * @param p 数据包指针
 * @param data 要添加的数据指针
 * @param len 数据长度
 */
void buffer_u8(dgus_packet *p, uint8_t *data, size_t len)
{
    memcpy(&p->data.cdata[p->len], data, len);
    p->len += len;
}

/**
 * @brief 向输出缓冲区添加16位变量
 * 
 * 将n个16位变量添加到数据包的输出缓冲区末尾，自动处理字节序转换
 * 
 * @param p 数据包指针
 * @param data 要添加的数据指针
 * @param len 数据长度
 */
void buffer_u16(dgus_packet *p, uint16_t *data, size_t len)
{
    for (int i = 0; i < len; i++)
    {
        uint16_t pt = data[i];
        auto pn = (uint16_t)(SWP16(pt));
        memcpy(&p->data.cdata[p->len], &pn, 2);
        p->len += 2;
    }
}

/**
 * @brief 向输出缓冲区添加32位变量
 * 
 * 将n个32位变量添加到数据包的输出缓冲区末尾，自动处理字节序转换
 * 
 * @param p 数据包指针
 * @param data 要添加的数据指针
 * @param len 数据长度
 */
void buffer_u32(dgus_packet *p, const uint32_t *data, size_t len)
{
    for (int i = 0; i < len; i++)
    {
        uint32_t t = SWP32(data[i]);
        memcpy(&p->data.cdata[p->len], &t, 4);
        p->len += 4;
    }
}

/**
 * @brief 向输出缓冲区添加单个32位变量
 * 
 * 将单个32位变量添加到数据包的输出缓冲区末尾，根据数据大小自动选择16位或32位格式
 * 
 * @param p 数据包指针
 * @param data 要添加的数据
 */
void buffer_u32_1(dgus_packet *p, uint32_t data)
{
    if (data < 0xFFFF)
    {
        buffer_u16(p, (uint16_t *)&data, 1);
    }
    else
    {
        uint32_t t = SWP32(data);
        memcpy(&p->data.cdata[p->len], &t, 4);
        p->len += 4;
    }
}

/**
 * @brief 初始化数据包缓冲区
 * 
 * 重新初始化数据包缓冲区，清空所有数据
 * 
 * @return 初始化后的数据包指针
 */
dgus_packet *dgus_packet_init()
{
    static dgus_packet d;
    memset(&d, 0, sizeof(d));
    d.len = 0;
    return &d;
}

/**
 * @brief 设置数据包中的数据
 * 
 * 在数据包的指定偏移位置设置数据
 * 
 * @param p 数据包指针
 * @param offset 数据偏移量
 * @param data 要设置的数据指针
 * @param len 数据长度
 */
void dgus_packet_set_data(dgus_packet *p, uint8_t offset, uint8_t *data, uint8_t len)
{
    memcpy(&p->data.cdata[offset], data, len);
}

/**
 * @brief 请求读取变量
 * 
 * 向DGUS设备发送请求，读取指定地址的变量
 * 
 * @param addr 变量地址
 * @param len 要读取的数据长度
 * @return 操作结果
 */
DGUS_RETURN dgus_request_var(uint16_t addr, uint8_t len)
{
    dgus_packet *d = dgus_packet_init();
    buffer_u16(d, &addr, 1);
    buffer_u8(d, &len, 1);
    send_data(DGUS_CMD_VAR_R, d);

    // 异步等待回复
    return DGUS_OK;
}

/**
 * @brief 同步读取VAR寄存器的8位变量
 * 
 * 从VAR寄存器同步读取n个16位变量，自动处理字节序转换
 * 
 * @param addr 变量地址
 * @param buf 接收数据的缓冲区
 * @param len 要读取的数据长度
 * @return 操作结果
 */
DGUS_RETURN dgus_get_var8(uint16_t addr, uint8_t *buf, uint8_t len)
{
    dgus_packet *d = dgus_packet_init();
    buffer_u16(d, &addr, 1);
    buffer_u8(d, &len, 1);
    send_data(DGUS_CMD_VAR_R, d);

    DGUS_RETURN r = _polling_wait();
    if (r != DGUS_OK)
        return r;

    // 收到数据包
    memcpy(buf, recvdata, len);
    for (int i = 0; i < len; i += 2)
    {
        auto *bp = (uint16_t *)(&buf[i]);
        *bp = (uint16_t)(SWP16(*bp));
    }

    return DGUS_OK;
}

/**
 * @brief 同步读取VAR寄存器的变量
 * 
 * 从VAR寄存器同步读取n个变量
 * 
 * @param addr 变量地址
 * @param buf 接收数据的缓冲区
 * @param len 要读取的数据长度
 * @return 操作结果
 */
DGUS_RETURN dgus_get_var(uint16_t addr, uint8_t *buf, uint8_t len)
{
    dgus_packet *d = dgus_packet_init();
    buffer_u16(d, &addr, 1);
    buffer_u8(d, &len, 1);
    send_data(DGUS_CMD_VAR_R, d);

    DGUS_RETURN r = _polling_wait();
    if (r != DGUS_OK)
        return r;

    // 收到数据包
    memcpy(buf, (uint8_t *)recvdata, len);

    return DGUS_OK;
}

/**
 * @brief 设置VAR缓冲区中的变量
 * 
 * 在VAR缓冲区中设置变量，数据宽度为16位
 * 
 * @param addr 变量地址
 * @param data 要设置的数据
 * @return 操作结果
 */
DGUS_RETURN dgus_set_var(uint16_t addr, uint32_t data)
{
    dgus_packet *d = dgus_packet_init();
    buffer_u16(d, &addr, 1);
    buffer_u32_1(d, data);
    return send_data(DGUS_CMD_VAR_W, d);
}

/**
 * @brief 设置VAR缓冲区中的8位变量
 * 
 * 在VAR缓冲区中设置8位变量
 * 
 * @param addr 变量地址
 * @param data 要设置的数据指针
 * @param len 数据长度
 * @return 操作结果
 */
DGUS_RETURN dgus_set_var8(uint16_t addr, uint8_t *data, uint8_t len)
{
    dgus_packet *d = dgus_packet_init();
    buffer_u16(d, &addr, 1);
    buffer_u8(d, data, len);
    return send_data(DGUS_CMD_VAR_W, d);
}

/**
 * @brief 设置命令
 * 
 * 向DGUS设备发送命令
 * 
 * @param addr 命令地址
 * @param data 命令数据
 * @param len 数据长度
 * @return 操作结果
 */
DGUS_RETURN dgus_set_cmd(uint16_t addr, uint8_t *data, uint8_t len)
{
    dgus_packet *d = dgus_packet_init();
    buffer_u16(d, &addr, 1);
    buffer_u8(d, data, len);
    return send_data(DGUS_CMD_REG_R, d);
}

/**
 * @brief 获取命令
 * 
 * 从DGUS设备获取命令
 * 
 * @param addr 命令地址
 * @param data 接收命令数据的缓冲区
 * @param len 数据长度
 * @return 操作结果
 */
DGUS_RETURN dgus_get_cmd(uint16_t addr, uint8_t *data, uint8_t len)
{
    dgus_packet *d = dgus_packet_init();
    buffer_u16(d, &addr, 1);
    buffer_u8(d, data, len);

    send_data(DGUS_CMD_REG_W, d);

    DGUS_RETURN r = _polling_wait();
    if (r != DGUS_OK)
        return r;

    // 收到数据包
    for (unsigned long i = 0; i < len * 2; i += 2)
    {
        data[i] = recvdata[1 + i];
        data[i + 1] = recvdata[0 + i];
    }
    return DGUS_OK;
}

/**
 * @brief 设置数据包长度
 * 
 * 设置数据包的数据长度
 * 
 * @param p 数据包指针
 * @param len 数据长度
 */
void dgus_packet_set_len(dgus_packet *p, uint8_t len)
{
    p->len = len;
}

/**
 * @brief 获取接收缓冲区
 * 
 * 获取接收数据的缓冲区指针
 * 
 * @return 接收缓冲区指针
 */
uint8_t *dgus_packet_get_recv_buffer()
{
    return recvdata;
}

/**
 * @brief 轮询读取16位数据
 * 
 * 轮询等待并读取16位数据，自动处理字节序转换
 * 
 * @param buf 接收数据的缓冲区
 * @param len 数据长度
 * @return 操作结果
 */
DGUS_RETURN _polling_read_16(uint8_t *buf, uint8_t len)
{
    DGUS_RETURN r = _polling_wait();
    if (r != DGUS_OK)
        return r;

    // 收到数据包
    for (unsigned long i = 0; i < len * 2; i += 2)
    {
        const uint8_t *recvdata1 = dgus_packet_get_recv_buffer();
        buf[i] = recvdata1[1 + i];
        buf[i + 1] = recvdata1[0 + i];
    }

    return r;
}

/**
 * @brief 处理传入的数据包
 * 
 * 处理从DGUS设备接收的数据包，解析命令和数据
 * 
 * @param data 数据包数据
 * @param cmd 命令类型
 * @param len 数据长度
 * @return 处理结果，PACKET_OK表示成功处理OK响应，其他值表示数据长度
 */
static int handlePacket(char *data, uint8_t cmd, uint8_t len)
{
    uint16_t addr;
    uint8_t bytelen = 0;

    if (len == 0x02 && (cmd == DGUS_CMD_VAR_W || cmd == DGUS_CMD_REG_W) && (data[0] == 'O') &&
        (data[1] == 'K'))
    { // 写入字节的响应
        DEBUG_PRINTF("OK\n")
        return PACKET_OK;
    }
    else if (cmd == DGUS_CMD_VAR_R)
    {
        addr = (uint16_t)(SWP16(*(uint16_t *)data));
        bytelen = data[2];

        for (unsigned long i = 0; i < bytelen * 2; i += 2)
        {
            data[i] = data[4 + i];
            data[i + 1] = data[3 + i];
        }
    }
    else if (cmd == DGUS_CMD_REG_R)
    {
        // 从寄存器读取页面的响应
        addr = data[0];
        bytelen = data[1];

        for (uint8_t i = 0; i < bytelen; i++)
        {
            data[i] = data[2 + i];
        }
    }

    DEBUG_PRINTF("CMD 0x%02x : PLEN %d : LEN %d : ADDR 0x%02x : DATA: ", cmd, len, bytelen, addr)
    for (uint8_t i = 0; i < bytelen; i += 2)
    {
        DEBUG_PRINTF("0x%04x ", (uint16_t) *(uint16_t *)(data + i))
    }
    DEBUG_PRINTF("\n")

    if (recvHandler)
        recvHandler(data, cmd, len, addr, bytelen);

    return bytelen;
}
