/**
 * @file dgusii.h
 * @author Barry Carter
 * @date 01 Jan 2021
 * @brief DGUS II LCD驱动C++包装类
*/

#ifndef RTE_KB1281_DGUSII_H
#define RTE_KB1281_DGUSII_H

// #include <kSerial.h>
// #include <logger_rte.h>
#include <dgus.h>
#include <cstdio>  // 添加 printf 支持
#include <cstring> // 添加字符串处理支持
#include "rtos.h"  // 添加 RTOS 抽象层

/**
 * @class dgusii
 * @brief DGUS II LCD驱动的C++包装类
 * 
 * 此类提供了与DGUS II LCD显示屏通信的高级接口。
 * 它处理串行通信、互斥锁，并提供控制显示屏各个方面的方法，如页面、变量和声音。
 */
class dgusii {
public:
    /**
     * @brief 初始化DGUS II LCD接口
     * 
     * @param power_pin 用于控制显示屏电源的GPIO引脚（在非嵌入式环境中忽略）
     * @return 成功返回0，失败返回非0值
     */
    int begin(uint8_t power_pin) {
        pwrPin = power_pin;
        poweron = true;
        lock = rtos::Create_Mutex();
        // 注意：在非嵌入式环境中，串口初始化由主程序处理
        // serial->begin(115200);  // 移除Arduino串口初始化
        // pinMode(power_pin, OUTPUT);  // 移除Arduino GPIO函数
        // digitalWrite(power_pin, HIGH);  // 移除Arduino GPIO函数
        dgus_init(ser_available_handler_cb, ser_recv_handler_cb, ser_send_handler_cb, packet_handler_cb);
        return 0;
    }

    /**
     * @brief 控制蜂鸣器声音
     * 
     * @param b 0停止蜂鸣，1开始蜂鸣
     */
    static void beep(uint8_t b) {
        rtos::mutex_lock(lock);
        if (poweron) {
            state = dgus_play_sound(1, 1, 64, b ? 2 : 0);
        }
        rtos::mutex_unlock(lock);
    }

    /**
     * @brief 在显示屏上设置字符串变量
     * 
     * @param index 要写入的VAR地址
     * @param var 字符串数据指针
     */
    static void set_var_str(uint16_t index, uint8_t *var) {
        // DEBUG_PRINTF("set_var_str 0x%x %s\n", index, var);
        int len = strlen((const char *) var);
        if (len > 20) len = 20;
        rtos::mutex_lock(lock);
        if (poweron)
            state = dgus_set_var8(index, var, len);
        rtos::mutex_unlock(lock);
        if (state != 0) {
            DEBUG_PRINTF("set_var_str 0x%x %d\n", index, state);
        }
    }

    /**
     * @brief 设置显示屏的当前页面
     * 
     * @param page 要显示的页面ID
     */
    static void set_page(uint8_t page) {
        DEBUG_PRINTF("set_page %d\n", page);
        uint8_t pg = 0;
        if (poweron) {
            do {
                rtos::mutex_lock(lock);
                state = dgus_set_page(page);
                rtos::mutex_unlock(lock);
                if (state != 0) {
                    DEBUG_PRINTF("set_page %d failed\n", state);
                }
                rtos::mutex_lock(lock);
                DGUS_RETURN r = dgus_get_var(PicPage, &pg, 1);
                rtos::mutex_unlock(lock);
            } while (page != pg);
        }
    }

    /**
     * @brief 在显示屏上设置数值变量
     * 
     * @param addr 要写入的VAR地址
     * @param data 要发送的数据（32位整数）
     */
    static void set_var(uint16_t addr, uint32_t data) {
        // DEBUG_PRINTF("set_var_str %d\n", addr);
        if (poweron) {
            do {
                rtos::mutex_lock(lock);
                state = dgus_set_var(addr, data);
                rtos::mutex_unlock(lock);
                if (state) {
                    DEBUG_PRINTF("set_var_str 0x%x = %d %d\n", addr, data, state);
                }
            } while (state != 0);
        }
    }

    // static void set_pvar(uint16_t addr, uint8_t *data, uint8_t size) {
    //     // logger.debug("set_var_str %d", addr);
    //     dgus_set_var8(addr, data, size);
    // }

    /**
     * @brief 从显示屏获取变量
     * 
     * @param adr 要读取的VAR地址
     * @param data 用于存储读取数据的缓冲区指针
     * @param size 要读取的数据大小（字节）
     */
    static void get_var(uint16_t adr, uint8_t *data, uint8_t size) {
        if (!poweron) return;
        do {
            rtos::mutex_lock(lock);
            state = dgus_get_var(adr, data, size);
            rtos::mutex_unlock(lock);
            if (state) {
                DEBUG_PRINTF("get_var 0x%x size=%d %d\n", adr, size, state);
            }
        } while (state != 0);
    }

    /**
     * @brief 获取显示屏的当前页面
     * 
     * @return 当前页面ID
     */
    static uint8_t get_page() {
        uint16_t p;
        p = 255;
        do {
            rtos::mutex_lock(lock);
            if (poweron)
                state = dgus_get_page(&p);
            rtos::mutex_unlock(lock);
            if (state) {
                DEBUG_PRINTF("get_page %d\n", state);
            }
        } while (state != 0);
        return p;
    }

    /**
     * @brief 设置显示屏亮度
     * 
     * @param val 亮度值（0-100）
     */
    static void set_brightness(uint8_t val) {
        if (!poweron) return;
        do {
            rtos::mutex_lock(lock);
            state = dgus_set_brightness(val);
            rtos::mutex_unlock(lock);
            if (state) {
                DEBUG_PRINTF("set_brightness %d\n", state);
            }
        } while (state != 0);
        DEBUG_PRINTF("set_brightness %d\n", val);
    }

    /**
     * @brief 串口可用数据处理回调函数
     * 
     * @return 可读取的字节数
     */
    static uint8_t ser_available_handler_cb();

    /**
     * @brief 串口接收数据处理回调函数
     * 
     * @return 接收到的字节
     */
    static char ser_recv_handler_cb();

    /**
     * @brief 串口发送数据处理回调函数
     * 
     * @param data 要发送的数据指针
     * @param len 要发送的数据长度（字节）
     */
    static void ser_send_handler_cb(const char *data, size_t len);

    /**
     * @brief 数据包处理回调函数
     * 
     * @param data 接收到的数据指针
     * @param cmd 命令类型
     * @param len 数据长度（字节）
     * @param addr 数据地址
     * @param bytelen 数据的字节长度
     */
    static void packet_handler_cb(char *data, uint8_t cmd, uint8_t len, uint16_t addr, uint8_t bytelen);

    static bool poweron;           /**< 显示屏电源状态 */
    static uint8_t pwrPin;         /**< 电源控制GPIO引脚（在非嵌入式环境中忽略） */
    static void shutdown(bool b);  /**< 关闭显示屏（在非嵌入式环境中忽略） */
    static uint8_t state;          /**< 显示屏当前状态 */
    static mutex_t lock;           /**< 用于线程安全的互斥锁 */
};

#endif // RTE_KB1281_DGUSII_H
