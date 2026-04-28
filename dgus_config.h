/**
 * @file dgus_config.h
 * @author Barry Carter
 * @date 01 Jan 2021
 * @brief DGUS II LCD驱动配置
 */

/**
 * @brief 串口通信超时时间（毫秒）
 */
#define SEND_TIMEOUT        2000

/**
 * @brief ACK模式配置
 * ACK_MODE_OK_WAIT = 发送数据时等待OK数据包
 * ACK_MODE_OK_DISABLED = 当固件未启用ACK（OK数据包）时设置
 */
#define ACK_MODE            ACK_MODE_OK_DISABLED

/**
 * @brief 接收缓冲区大小（字节）
 */
#define RECV_BUFFER_SIZE    32

/**
 * @brief 发送缓冲区大小（字节）
 */
#define SEND_BUFFER_SIZE    32

/**
 * @brief 启用或禁用调试打印
 * 0 = 禁用调试打印
 * 1 = 启用调试打印
 */
#define DEBUG_PRINT_ENABLED 1

/**
 * @brief 调试打印宏
 * 如果DEBUG_PRINT_ENABLED为1，将打印调试信息
 * 如果DEBUG_PRINT_ENABLED为0，将不执行任何操作
 */
#if DEBUG_PRINT_ENABLED
#define DEBUG_PRINTF(...) { printf(__VA_ARGS__); }
#else
#define DEBUG_PRINTF(...) {}
#endif

/**
 * @brief 标准数据包头部签名字节
 */
#define HEADER0 0x5A        /**< 数据包头部的第一个字节 */
#define HEADER1 0xA5        /**< 数据包头部的第二个字节 */
