/**
 * @file dgus_control_curve.c
 * @author Barry Carter
 * @date 01 Jan 2021
 * @brief DGUS II LCD驱动曲线绘制工具函数
 */
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>
#include "dgus.h"
#include "dgus_control_curve.h"

/**
 * @brief 曲线数据结构体
 * 
 * 用于存储曲线的通道数据
 */
typedef struct curve_data_t {
  uint8_t channel_id;      /**< 通道ID */
  uint8_t capacity_words;  /**< 容量（数据点数量） */
  uint8_t used_words;      /**< 已使用的数据点数量 */
  uint16_t *data;          /**< 数据指针 */
} curve_data; /**< 曲线数据的本地应用存储 */

/**
 * @brief 曲线结构体
 * 
 * 用于管理多个曲线通道
 */
struct curve {
  uint8_t channel_count;    /**< 通道总数 */
  uint8_t _initted_count;   /**< 已初始化的通道数量 */
  curve_data curves[];      /**< 曲线数据数组（柔性数组成员） */
};

/**
 * @brief 曲线数据更新的简洁格式
 * 
 * 这是用于更新曲线的简洁格式，但在我的设备上似乎不工作
 */
typedef struct __attribute__((packed)) dgus_curve_data_t {
  uint8_t channels; // 要更新的通道位字段
  uint16_t data[16]; // 曲线数据
} dgus_curve_data; /**< 曲线数据包格式数据 */

/**
 * @brief 创建新的曲线缓冲区，分配所需的内存
 * 
 * @param num_curves DGUS上启用的通道数量
 * @param datapoint_buffer_len 一次要发送的数据量
 * @return 曲线的不透明引用
 */
curve *dgus_curve_buffer_create(uint8_t num_curves, uint8_t datapoint_buffer_len) {
  size_t sz = sizeof(curve) + 
              (sizeof(curve_data) * num_curves);
  curve *c = calloc(1, sz);
  DEBUG_PRINTF("SZ %ld\n", sz)
  if (!c)
    return NULL;

  c->channel_count = num_curves;
  for (int i = 0; i < num_curves; i++) {
    c->curves[i].capacity_words = datapoint_buffer_len;
  }

  return c;
}

/**
 * @brief 初始化曲线通道
 * 
 * @param cur 曲线句柄
 * @param channel_id 要初始化的通道ID
 */
void dgus_curve_init_channel(curve *cur, uint8_t channel_id) {
  cur->curves[cur->_initted_count].channel_id = channel_id;
  cur->curves[cur->_initted_count].data = calloc(1, sizeof(uint16_t) * cur->curves[cur->_initted_count].capacity_words);
  cur->_initted_count++;
  return;
}

/**
 * @brief 销毁曲线缓冲区并释放所有相关内存
 * 
 * @param cur 要销毁的曲线句柄
 */
void dgus_curve_destroy(curve *cur) {
  for (int i = 0; i < cur->channel_count; i++) {
      free(cur->curves[i].data);
  }
  free(cur);
}

/**
 * @brief 向曲线缓冲区添加数据，用于批量发送
 * 
 * @param cur 曲线句柄
 * @param chan_id 通道ID
 * @param data 要添加的数据
 * @return 操作结果，如#DGUS_OK、#DGUS_CURVE_BUFFER_FULL或#DGUS_CURVE_CHANNEL_NOT_FOUND
 */
DGUS_RETURN dgus_curve_add_data(curve *cur, uint8_t chan_id, uint16_t data) {
  for(int i = 0; i < cur->_initted_count; i++) {
    if (cur->curves[i].channel_id == chan_id) {
      if (cur->curves[i].used_words >= cur->curves[i].capacity_words)
        return DGUS_CURVE_BUFFER_FULL;
      cur->curves[i].data[cur->curves[i].used_words] = data;
      cur->curves[i].used_words++;
      return DGUS_OK;
    }
  }

  return DGUS_CURVE_CHANNEL_NOT_FOUND;
}

/**
 * @brief 发送曲线数据到DGUS显示屏
 * 
 * 构建一个包含所有曲线数据的数据包，并发送到曲线处理器
 * 
 * @param cur 曲线句柄
 * @return 操作结果，如#DGUS_OK
 */
DGUS_RETURN dgus_curve_send_data(curve *cur) {
  // 构建包含所有曲线数据的数据包
  dgus_packet *d = dgus_packet_init();
  uint16_t temp16 = 0;
  uint8_t temp8 = 0;

  // 写入曲线地址
  temp16 = CURVE_ADDRESS;
  buffer_u16(d, &temp16, 1);
  // 写入头部（5aa5）
  temp16 = CURVE_HEADER;
  buffer_u16(d, &temp16, 1);

  // 写入此负载包含的通道总数
  // 例如，发送到通道1和3，总数为"2"个通道
  buffer_u8(d, &cur->_initted_count, 1); // 通道数量
  // 始终为0
  temp8 = 0;
  buffer_u8(d, &temp8, 1);

  // 写入每个通道及其数据
  // 格式：[通道ID][字数][数据字]...
  for (int i = 0; i < cur->_initted_count; i++) {
    
    curve_data *cd = &cur->curves[i];
    if (cd->used_words == 0) {
        DEBUG_PRINTF("C \n")
      temp8 = cur->_initted_count - 1;
      // 减少我们要发送的通道数量
      dgus_packet_set_data(d, 4, &temp8, 1);
      continue;
    }

    // 写入通道ID
    buffer_u8(d, &cd->channel_id, 1);
    // 写入字数
    buffer_u8(d, &cd->used_words, 1);
    // 写入数据
    buffer_u16(d, cd->data, cd->used_words);
  }
  
  // 发送数据
  send_data(DGUS_CMD_VAR_W, d);

  // 重置所有通道的已使用字数
  for (int i = 0; i < cur->_initted_count; i++) {
    cur->curves[i].used_words = 0;
  }
    return DGUS_OK;
}

/**
 * @brief 重置屏幕上的曲线
 * 
 * 此函数目前尚未完全实现，仅返回0
 * 
 * @param cur 曲线句柄
 * @param chan_id 通道ID
 * @return 操作结果，如#DGUS_OK
 */
DGUS_RETURN dgus_curve_reset(curve *cur, uint8_t chan_id) {
    // 目前还不清楚这里要做什么
    return DGUS_OK;
}