/**
 * @file dgus_control_text.c
 * @author Barry Carter
 * @date 01 Jan 2021
 * @brief DGUS II LCD文本实用工具
 */
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stddef.h>
#include <time.h> 
#include "dgus.h"
#include "dgus_control_text.h"


/**
 * @brief 8位和16位数据转换联合体
 * 
 * 用于在8位数据和16位数据之间进行转换
 */
union eight_adapt {
  uint8_t u8[2];     /**< 8位数据数组 */
  uint16_t u16;       /**< 16位数据 */
};

/**
 * @brief 从指定地址读取文本
 * 
 * 使用0x02 GBK格式时，以8位数据格式读取
 * 
 * @param addr 要读取的VAR地址
 * @param buf 用于存储读取文本的缓冲区指针
 * @param len 要读取的字节数
 * @return 操作结果，如#DGUS_TIMEOUT
 */
DGUS_RETURN dgus_get_text(uint16_t addr, uint8_t *buf, uint8_t len) {
  dgus_packet *d = dgus_packet_init(addr);
  buffer_u16(d, &addr, 1);
  buffer_u8(d, &len, 1);
  send_data(DGUS_CMD_VAR_R, d);
  return _polling_read_16(buf, len);
}

/**
 * @brief 在VAR缓冲区中设置变量
 * 
 * 使用0x02 GBK格式时，数据宽度为8位
 * 
 * @param addr 要写入的VAR地址
 * @param text 要发送的文本，必须以null结尾
 * @return 操作结果，如#DGUS_TIMEOUT
 */
DGUS_RETURN dgus_set_text(uint16_t addr, char *text) {
  return dgus_set_text_padded(addr, text, 0);
}

/**
 * @brief 设置文本并使用空字符串填充剩余空间
 * 
 * @param addr 要写入的VAR地址
 * @param text 要发送的文本，必须以null结尾
 * @param len 文本长度，如果为0则使用strlen计算
 * @return 操作结果，如#DGUS_TIMEOUT
 */
DGUS_RETURN dgus_set_text_padded(uint16_t addr, char *text, uint8_t len) {
  dgus_packet *d = dgus_packet_init();
  buffer_u16(d, &addr, 1);
  if (len == 0)
    len = strlen(text);
  buffer_u8(d, text, len);
  // 覆盖数据包长度以发送填充数据
  dgus_packet_set_len(d, len);

  return send_data(DGUS_CMD_VAR_W, d);
}

/**
 * @brief 获取文本显示的VP指针地址
 * 
 * 仅在启用SP时工作。addr是SP地址
 * 
 * @param addr SP地址
 * @param vp 用于存储VP地址的指针
 * @return 操作结果，如#DGUS_TIMEOUT
 */
DGUS_RETURN dgus_get_text_vp(uint16_t addr, uint16_t *vp) {
  return dgus_get_var(addr + offsetof(dgus_control_text_display, vp), vp, 1);
}

/**
 * @brief 设置文本显示的VP指针地址
 * 
 * 仅在启用SP时工作。addr是SP地址
 * 
 * @param addr SP地址
 * @param vp 要设置的VP地址
 * @return 操作结果，如#DGUS_TIMEOUT
 */
DGUS_RETURN dgus_set_text_vp(uint16_t addr, uint16_t vp) {
  return dgus_set_var(addr + offsetof(dgus_control_text_display, vp), vp);
}

/**
 * @brief 获取文本在屏幕上的位置
 * 
 * 仅在启用SP时工作。addr是SP地址
 * 
 * @param addr SP地址
 * @param pos 用于存储位置信息的指针
 * @return 操作结果，如#DGUS_TIMEOUT
 */
DGUS_RETURN dgus_get_text_pos(uint16_t addr, dgus_control_position *pos) {
  uint16_t d[sizeof(dgus_control_position)/2];
  memcpy(d, pos, sizeof(dgus_control_position));
  return dgus_get_var(addr + offsetof(dgus_control_text_display, pos), d, 2);
}

/**
 * @brief 设置文本在屏幕上的位置
 * 
 * 仅在启用SP时工作。addr是SP地址
 * 
 * @param addr SP地址
 * @param pos 要设置的位置信息
 * @return 操作结果，如#DGUS_TIMEOUT
 */
DGUS_RETURN dgus_set_text_pos(uint16_t addr, dgus_control_position pos) {
  uint16_t npos[sizeof(dgus_control_position)];
  memcpy(npos, &npos, sizeof(dgus_control_position));
  uint16_t newaddr = addr + offsetof(dgus_control_text_display, pos);
  dgus_packet *d = dgus_packet_init();
  buffer_u16(d, &newaddr, 1);
  buffer_u16(d, npos, member_size(dgus_control_text_display, pos) / 2);
  return send_data(DGUS_CMD_VAR_W, d);
}

/**
 * @brief 获取文本颜色
 * 
 * 仅在启用SP时工作。addr是SP地址
 * 
 * @param addr SP地址
 * @param colour 用于存储颜色信息的指针
 * @return 操作结果，如#DGUS_TIMEOUT
 */
DGUS_RETURN dgus_get_text_colour(uint16_t addr, uint16_t *colour) {
  return dgus_get_var(addr + offsetof(dgus_control_text_display, colour), (uint8_t *)colour, 1);
}

/**
 * @brief 设置文本颜色
 * 
 * 仅在启用SP时工作。addr是SP地址
 * 
 * @param addr SP地址
 * @param colour 要设置的颜色信息
 * @return 操作结果，如#DGUS_TIMEOUT
 */
DGUS_RETURN dgus_set_text_colour(uint16_t addr, uint16_t colour) {
  return dgus_set_var(addr + offsetof(dgus_control_text_display, colour), colour);
}

/**
 * @brief 获取包含文本的框大小
 * 
 * 仅在启用SP时工作。addr是SP地址
 * 
 * @param addr SP地址
 * @param size 用于存储大小信息的指针
 * @return 操作结果，如#DGUS_TIMEOUT
 */
DGUS_RETURN dgus_get_text_bounding_size(uint16_t addr, dgus_control_size *size) {
  uint16_t sz[sizeof(dgus_control_size)/2];
  memcpy(sz, size, sizeof(dgus_control_size)/2);
  return dgus_get_var(addr + offsetof(dgus_control_text_display, size), sz, member_size(dgus_control_text_display, size) / 2 );
}

/**
 * @brief 设置包含文本的框大小
 * 
 * 仅在启用SP时工作。addr是SP地址
 * 
 * @param addr SP地址
 * @param size 要设置的大小信息
 * @return 操作结果，如#DGUS_TIMEOUT
 */
DGUS_RETURN dgus_set_text_bounding_size(uint16_t addr, dgus_control_size size) {
  uint16_t sz[sizeof(dgus_control_size)/2];
  memcpy(sz, &size, sizeof(dgus_control_size));
  uint16_t newaddr = addr + offsetof(dgus_control_text_display, size);
  dgus_packet *d = dgus_packet_init();
  buffer_u16(d, &newaddr, 1);
  buffer_u16(d, sz, member_size(dgus_control_text_display, size) / 2);
  return send_data(DGUS_CMD_VAR_W, d);
}

/**
 * @brief 获取文本长度
 * 
 * 仅在启用SP时工作。addr是SP地址
 * 
 * @param addr SP地址
 * @param len 用于存储文本长度的指针
 * @return 操作结果，如#DGUS_TIMEOUT
 */
DGUS_RETURN dgus_get_text_len(uint16_t addr, uint16_t *len) {
  return dgus_get_var(addr + offsetof(dgus_control_text_display, text_len), (uint8_t *)len, 1);
}

/**
 * @brief 设置文本长度
 * 
 * 仅在启用SP时工作。addr是SP地址
 * 
 * @param addr SP地址
 * @param len 要设置的文本长度
 * @return 操作结果，如#DGUS_TIMEOUT
 */
DGUS_RETURN dgus_set_text_len(uint16_t addr, uint16_t len) {
  return dgus_set_var(addr + offsetof(dgus_control_text_display, text_len), len);
}

/**
 * @brief 获取当前字体ID
 * 
 * 仅在启用SP时工作。addr是SP地址
 * 
 * @param addr SP地址
 * @param font0 用于存储第一个字体ID的指针
 * @param font1 用于存储第二个字体ID的指针
 * @return 操作结果，如#DGUS_TIMEOUT
 */
DGUS_RETURN dgus_get_text_fonts(uint16_t addr, uint8_t *font0, uint8_t *font1) {
  uint8_t fonts[2];
  DGUS_RETURN r = dgus_get_var(addr + offsetof(dgus_control_text_display, font_0_id), fonts, 1);
  if (r != DGUS_OK) return r;

  *font0 = fonts[0];
  *font1 = fonts[1];
  return r;
}

/**
 * @brief 设置字体ID
 * 
 * 仅在启用SP时工作。addr是SP地址
 * 
 * @param addr SP地址
 * @param font0 要设置的第一个字体ID
 * @param font1 要设置的第二个字体ID
 * @return 操作结果，如#DGUS_TIMEOUT
 */
DGUS_RETURN dgus_set_text_fonts(uint16_t addr, uint8_t font0, uint8_t font1) {
  union eight_adapt f; f.u8[0] = font0; f.u8[1] = font1;
  return dgus_set_var(addr + offsetof(dgus_control_text_display, font_0_id), f.u16);
}

/**
 * @brief 获取字体点阵大小
 * 
 * 仅在启用SP时工作。addr是SP地址
 * 
 * @param addr SP地址
 * @param fontx_dots 用于存储字体X方向点阵大小的指针
 * @param fonty_dots 用于存储字体Y方向点阵大小的指针
 * @return 操作结果，如#DGUS_TIMEOUT
 */
DGUS_RETURN dgus_get_text_font_dots(uint16_t addr, uint8_t *fontx_dots, uint8_t *fonty_dots) {
  uint8_t fonts[2];
  DGUS_RETURN r = dgus_get_var(addr + offsetof(dgus_control_text_display, font_x_dots), fonts, 1);
  if (r != DGUS_OK) return r;

  *fontx_dots = fonts[0];
  *fonty_dots = fonts[1];
  return r;
}

/**
 * @brief 设置字体点阵大小
 * 
 * 仅在启用SP时工作。addr是SP地址
 * 
 * @param addr SP地址
 * @param fontx_dots 要设置的字体X方向点阵大小
 * @param fonty_dots 要设置的字体Y方向点阵大小
 * @return 操作结果，如#DGUS_TIMEOUT
 */
DGUS_RETURN dgus_set_text_font_dots(uint16_t addr, uint8_t fontx_dots, uint8_t fonty_dots) {
  union eight_adapt f; f.u8[0] = fontx_dots; f.u8[1] = fonty_dots;
  return dgus_set_var(addr + offsetof(dgus_control_text_display, font_x_dots), f.u16);
}

/**
 * @brief 获取文本编码模式和间距
 * 
 * 仅在启用SP时工作。addr是SP地址
 * 
 * @param addr SP地址
 * @param encode_mode 用于存储编码模式的指针
 * @param vert_distance 用于存储垂直间距的指针
 * @param horiz_distance 用于存储水平间距的指针
 * @return 操作结果，如#DGUS_TIMEOUT
 */
DGUS_RETURN dgus_get_text_encode_mode_distance(uint16_t addr, uint8_t *encode_mode, uint8_t *vert_distance, uint8_t *horiz_distance) {
  uint8_t fonts[2];
  DGUS_RETURN r = dgus_get_var(addr + offsetof(dgus_control_text_display, encode_mode), fonts, 1);
  if (r != DGUS_OK) return r;

  *encode_mode = fonts[0];
  *vert_distance = fonts[1];
  return r;
}


/**
 * @brief 设置文本编码模式和间距
 * 
 * 仅在启用SP时工作。addr是SP地址
 * 
 * @param addr SP地址
 * @param encode_mode 要设置的编码模式：0x00=8位, 0x01=GB2312, 0x02=GBK（与本库最兼容）, 0x03=BIG5, 0x04=SJIS, 0x05=UNICODE
 * @param vert_distance 垂直间距
 * @param horiz_distance 水平间距
 * @return 操作结果，如#DGUS_TIMEOUT
 */
DGUS_RETURN dgus_set_text_encode_mode_distance(uint16_t addr, uint8_t encode_mode, uint8_t vert_distance, uint8_t horiz_distance) {
  union eight_adapt f;
  f.u8[0] = encode_mode;
  f.u8[1] = vert_distance;
  return dgus_set_var(addr + offsetof(dgus_control_text_display, encode_mode), f.u16);  
}
