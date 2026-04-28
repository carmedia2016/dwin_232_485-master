#pragma once
/**
 * @file dgus_control_text.h
 * @author Barry Carter
 * @date 01 Jan 2021
 * @brief DGUS II LCD文本工具函数
 */
#include <stddef.h>
#include <stdint.h>
#include "dgus_reg.h"
#include "dgus.h"



typedef struct __attribute__((packed)) dgus_control_text_display {
  uint16_t vp;                   /**< 变量地址 */
  dgus_control_position pos;     /**< 位置 */
  uint16_t colour;               /**< 颜色 */
  dgus_control_size size;        /**< 大小 */
  uint16_t text_len;             /**< 文本长度 */
  uint8_t font_0_id;             /**< 字体0 ID */
  uint8_t font_1_id;             /**< 字体1 ID */
  uint8_t font_x_dots;           /**< 字体x点阵 */
  uint8_t font_y_dots;           /**< 字体y点阵 */
  uint8_t encode_mode;           /**< 编码模式 */
  uint8_t hor_distance;          /**< 水平距离 */
  uint8_t ver_distance;          /**< 垂直距离 */
  uint8_t reserved0;             /**< 保留 */
} dgus_control_text_display; /**< 文本SP寄存器的寄存器布局 */

/**
 * @brief 从VAR地址读取文本
 * 使用0x02 GBK时以8位数据格式读取
 * 
 * @param addr 变量地址
 * @param buf 接收缓冲区
 * @param len 读取长度
 * @return 响应，如#DGUS_TIMEOUT
 */
DGUS_RETURN dgus_get_text(uint16_t addr, uint8_t *buf, uint8_t len);

/**
 * @brief 将文本写入VAR地址
 * @warning DGUS在渲染时不进行字符串空终止。您需要事先清除该值，或使用dgus_set_text()
 * 
 * @param addr 要写入的地址
 * @param text 要发送的文本，必须以空字符终止
 * @return 响应，如#DGUS_TIMEOUT
 */
DGUS_RETURN dgus_set_text(uint16_t addr, char *text);


/**
 * @brief 将文本写入VAR地址，并清除字段长度@p len之后的所有文本
 * 
 * @param addr 变量地址
 * @param text 要发送的文本
 * @param len 字段长度
 * @return 响应，如#DGUS_TIMEOUT
 */
DGUS_RETURN dgus_set_text_padded(uint16_t addr, char *text, uint8_t len);

/**
 * @brief 获取内存中的VP指针地址
 * @note addr必须是SP地址，且SP必须启用
 * 例如：uint16_t vp; dgus_get_text_vp(0x4000, &vp);
 * 
 * @param addr 要读取的地址
 * @param vp 存储结果的变量，内存VP地址
 * @return 响应，如#DGUS_TIMEOUT
 */
DGUS_RETURN dgus_get_text_vp(uint16_t addr, uint16_t *vp);

/**
 * @brief 设置控件的虚拟指针VP地址
 * @note addr必须是SP地址，且SP必须启用
 * 
 * @param addr 变量地址
 * @param vp VP地址
 * @return 响应，如#DGUS_TIMEOUT
 */
DGUS_RETURN dgus_set_text_vp(uint16_t addr, uint16_t vp);

/**
 * @brief 获取文本在屏幕上的位置
 * @note addr必须是SP地址，且SP必须启用
 * 
 * @param addr 变量地址
 * @param pos 位置结构体指针
 * @return 响应，如#DGUS_TIMEOUT
 */
DGUS_RETURN dgus_get_text_pos(uint16_t addr, dgus_control_position *pos);

/**
 * @brief 设置文本在屏幕上的位置
 * @note addr必须是SP地址，且SP必须启用
 * 
 * @param addr 变量地址
 * @param pos 位置结构体
 * @return 响应，如#DGUS_TIMEOUT
 */
DGUS_RETURN dgus_set_text_pos(uint16_t addr, dgus_control_position pos);

/**
 * @brief 获取文本颜色
 * @note addr必须是SP地址，且SP必须启用
 * 
 * @param addr 变量地址
 * @param colour 颜色指针
 * @return 响应，如#DGUS_TIMEOUT
 */
DGUS_RETURN dgus_get_text_colour(uint16_t addr, uint16_t *colour);

/**
 * @brief 设置文本颜色
 * @note addr必须是SP地址，且SP必须启用
 * 
 * @param addr 变量地址
 * @param colour 颜色值
 * @return 响应，如#DGUS_TIMEOUT
 */
DGUS_RETURN dgus_set_text_colour(uint16_t addr, uint16_t colour);

/**
 * @brief 获取包含文本的框的大小
 * @note addr必须是SP地址，且SP必须启用
 * 
 * @param addr 变量地址
 * @param size 大小结构体指针
 * @return 响应，如#DGUS_TIMEOUT
 */
DGUS_RETURN dgus_get_text_bounding_size(uint16_t addr, dgus_control_size *size);

/**
 * @brief 设置包含文本的框的大小
 * @note addr必须是SP地址，且SP必须启用
 * 
 * @param addr 变量地址
 * @param size 大小结构体
 * @return 响应，如#DGUS_TIMEOUT
 */
DGUS_RETURN dgus_set_text_bounding_size(uint16_t addr, dgus_control_size size);

/**
 * @brief 获取文本长度
 * @note addr必须是SP地址，且SP必须启用
 * 
 * @param addr 变量地址
 * @param len 长度指针
 * @return 响应，如#DGUS_TIMEOUT
 */
DGUS_RETURN dgus_get_text_len(uint16_t addr, uint16_t *len);

/**
 * @brief 设置文本长度
 * @note addr必须是SP地址，且SP必须启用
 * 
 * @param addr 变量地址
 * @param len 长度值
 * @return 响应，如#DGUS_TIMEOUT
 */
DGUS_RETURN dgus_set_text_len(uint16_t addr, uint16_t len);

/**
 * @brief 获取当前字体ID
 * @note addr必须是SP地址，且SP必须启用
 * 
 * @param addr 变量地址
 * @param font0 字体0 ID指针
 * @param font1 字体1 ID指针
 * @return 响应，如#DGUS_TIMEOUT
 */
DGUS_RETURN dgus_get_text_fonts(uint16_t addr, uint8_t *font0, uint8_t *font1);

/**
 * @brief 设置字体ID
 * @note addr必须是SP地址，且SP必须启用
 * 
 * @param addr 变量地址
 * @param font0 字体0 ID
 * @param font1 字体1 ID
 * @return 响应，如#DGUS_TIMEOUT
 */
DGUS_RETURN dgus_set_text_fonts(uint16_t addr, uint8_t font0, uint8_t font1);

/**
 * @brief 获取省略号断点，即文本多长时显示...
 * @note addr必须是SP地址，且SP必须启用
 * 
 * @param addr 变量地址
 * @param fontx_dots 字体x点阵指针
 * @param fonty_dots 字体y点阵指针
 * @return 响应，如#DGUS_TIMEOUT
 */
DGUS_RETURN dgus_get_text_font_dots(uint16_t addr, uint8_t *fontx_dots, uint8_t *fonty_dots);

/**
 * @brief 设置省略号断点，即文本多长时显示...
 * @note addr必须是SP地址，且SP必须启用
 * 
 * @param addr 变量地址
 * @param fontx_dots 字体x点阵
 * @param fonty_dots 字体y点阵
 * @return 响应，如#DGUS_TIMEOUT
 */
DGUS_RETURN dgus_set_text_font_dots(uint16_t addr, uint8_t fontx_dots, uint8_t fonty_dots);

/**
 * @brief 获取文本编码模式和垂直间距
 * @note addr必须是SP地址，且SP必须启用
 * 
 * @param addr 变量地址
 * @param encode_mode 编码模式指针：0x00=8bit, 0x01=GB2312, 0x02=GBK（与本库最兼容）, 0x03=BIG5, 0x04=SJIS, 0x05=UNICODE
 * @param vert_distance 垂直间距指针
 * @param horiz_distance 水平间距指针
 * @return 响应，如#DGUS_TIMEOUT
 */
DGUS_RETURN dgus_get_text_encode_mode_distance(uint16_t addr, uint8_t *encode_mode, uint8_t *vert_distance, uint8_t *horiz_distance);

/**
 * @brief 设置文本编码模式和垂直间距
 * @note addr必须是SP地址，且SP必须启用
 * 
 * @param addr 变量地址
 * @param encode_mode 编码模式：0x00=8bit, 0x01=GB2312, 0x02=GBK（与本库最兼容）, 0x03=BIG5, 0x04=SJIS, 0x05=UNICODE
 * @param vert_distance 垂直间距
 * @param horiz_distance 水平间距
 * @return 响应，如#DGUS_TIMEOUT
 */
DGUS_RETURN dgus_set_text_encode_mode_distance(uint16_t addr, uint8_t encode_mode, uint8_t vert_distance, uint8_t horiz_distance);
