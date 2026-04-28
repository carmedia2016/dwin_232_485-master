#pragma once
/**
 * @file dgus_control_curve.h
 * @author Barry Carter
 * @date 01 Jan 2021
 * @brief DGUS II LCD驱动曲线控制函数
 */

/* 曲线 */
#include <stddef.h>
#include <stdint.h>
#include "dgus_reg.h"
#include "dgus.h"

/**
 * @brief 曲线的不透明引用
 */
typedef struct curve curve;
 
#define CURVE_ADDRESS 0x0310   /**< 写入每个数据点的VAR地址 */
#define CURVE_HEADER  0x5AA5   /**< 启用写入模式的CMD头 */

/**
 * @brief 实时曲线控制的SP结构
 */
typedef struct __attribute__((packed)) realtime_curve {
  uint8_t mode;                  /**< 模式 */
  uint8_t reserved_0;            /**< 保留 */
  uint16_t x;                    /**< x坐标 */
  uint16_t y;                    /**< y坐标 */
  uint16_t y_central;            /**< y中心点 */
  uint16_t vd_central;           /**< vd中心点 */
  uint16_t colour;               /**< 颜色 */
  uint16_t mul_y;                /**< y倍数 */
  uint8_t channel;               /**< 通道 */
  uint8_t distrance_horizontal;  /**< 水平距离 */
  uint8_t pixel_scale;           /**< 像素缩放 */
  uint8_t reserved[5];           /**< 保留 */
} realtime_curve; /**< 曲线数据 */

/**
 * @brief 初始化新的曲线缓冲区，分配所需内存
 * @warning 请参阅有关内存范围的数据表。如果启用通道，它将消耗VP内存。
 * 您不能将此内存重新用于其他控件。例如，
 * 通道0:  0x1000-0x17FF
 * 通道1:  0x1800-0x1FFF
 * ..
 * 通道7:  0x4800-0x4FFF
 * 
 * @note 如果通道未使用，您可以重新使用内存。如果您在任何地方使用该通道，都不能使用此内存。
 * 例如，使用不同页面并重新使用曲线内存将不起作用
 * 
 * @param num_curves DGUS上启用的通道数量
 * @param datapoint_buffer_len 一次应发送的数据量
 * @return curve* 曲线的不透明引用
 */
curve *dgus_curve_buffer_create(uint8_t num_curves, uint8_t datapoint_buffer_len);

/**
 * @brief 初始化通道
 * 
 * @param cur 曲线句柄
 * @param channel_id 要发送数据的通道ID
 */
void dgus_curve_init_channel(curve *cur, uint8_t channel_id);

/**
 * @brief 发送我们在曲线实例中聚合的数据
 * 
 * @param cur 曲线句柄
 * @return DGUS_RETURN 操作结果
 */
DGUS_RETURN dgus_curve_send_data(curve *cur);

/**
 * @brief 将一些数据追加到曲线缓冲区以进行批量发送
 * 
 * @param cur 曲线句柄
 * @param chan_id 通道ID
 * @param data 要追加的数据
 * @return DGUS_RETURN 缓冲区已满等
 */
DGUS_RETURN dgus_curve_add_data(curve *cur, uint8_t chan_id, uint16_t data);

/**
 * @brief 重置屏幕上的曲线。这不会影响缓冲区
 * 
 * @param cur 曲线句柄
 * @param chan_id 通道ID
 * @return DGUS_RETURN 操作结果
 */
DGUS_RETURN dgus_curve_reset(curve *cur, uint8_t chan_id);

/**
 * @brief 销毁曲线缓冲区和所有相关资源
 * 
 * @param cur 曲线句柄
 */
void dgus_curve_destroy(curve *cur);