/**
 * @file rtos.h
 * @brief RTOS抽象层 - 为DGUS库提供简单的RTOS功能
 * @author Barry Carter
 * @date 01 Jan 2021
 * 
 * 这是一个简化的RTOS抽象层，为DGUS库提供必要的RTOS功能。
 * 如果实际项目中有RTOS，应该替换为实际的RTOS头文件。
 */

#pragma once

#include <stdint.h>
#include <unistd.h>
#include <pthread.h>
#include <cstdlib>
#include <chrono>

// 类型定义
typedef uint32_t u32;
typedef pthread_mutex_t* mutex_t;

/**
 * @brief RTOS命名空间 - 包含所有RTOS相关功能
 */
namespace rtos {

/**
 * @brief 获取系统时钟节拍数（毫秒）
 * @return 当前系统时钟节拍数
 */
static inline u32 ticks(void) {
    // 使用系统时间作为简单的时钟节拍
    auto now = std::chrono::steady_clock::now();
    auto duration = now.time_since_epoch();
    return (u32)std::chrono::duration_cast<std::chrono::milliseconds>(duration).count();
}

/**
 * @brief 延时函数（毫秒）
 * @param ms 延时的毫秒数
 */
static inline void Delay(uint32_t ms) {
    usleep(ms * 1000); // 将毫秒转换为微秒
}

/**
 * @brief 创建互斥锁
 * @return 互斥锁句柄
 */
static inline mutex_t Create_Mutex(void) {
    pthread_mutex_t* mutex = (pthread_mutex_t*)malloc(sizeof(pthread_mutex_t));
    if (mutex) {
        pthread_mutex_init(mutex, NULL);
    }
    return mutex;
}

/**
 * @brief 获取互斥锁
 * @param mutex 互斥锁句柄
 */
static inline void mutex_lock(mutex_t mutex) {
    if (mutex) {
        pthread_mutex_lock(mutex);
    }
}

/**
 * @brief 释放互斥锁
 * @param mutex 互斥锁句柄
 */
static inline void mutex_unlock(mutex_t mutex) {
    if (mutex) {
        pthread_mutex_unlock(mutex);
    }
}

} // namespace rtos