/**
 * @file dgus_util.c
 * @author Barry Carter
 * @date 01 Jan 2021
 * @brief DGUS II LCD驱动实用工具函数
 */
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stddef.h>
#include <time.h> 
#include "dgus.h"
#include "dgus_util.h"

/**
 * @brief 切换DGUS显示屏的页面
 * 
 * @param page 要切换到的页面ID
 * @return 操作结果，如#DGUS_OK
 */
DGUS_RETURN dgus_set_page(uint8_t page) {
  return dgus_set_var(PicSetPage, PIC_SET_PAGE_BASE + page);
}

/**
 * @brief 获取DGUS显示屏当前显示的页面ID
 * 
 * @param page 用于存储当前页面ID的指针
 * @return 操作结果，如#DGUS_OK
 */
DGUS_RETURN dgus_get_page(uint16_t *page) {
  uint16_t pg = 0;
  DGUS_RETURN r = dgus_get_var(PicPage, &pg, 1);
  *page = pg;
  return r;
}

/**
 * @brief 设置指定地址图标的图标ID
 * 
 * @param icon_addr 图标的VAR地址
 * @param val 要设置的图标ID
 * @return 操作结果，如#DGUS_OK
 */
DGUS_RETURN dgus_set_icon(uint16_t icon_addr, uint8_t val) {
  return dgus_set_var(icon_addr, val);
}

/**
 * @brief 播放声音
 * 
 * @param sound_id 要播放的声音ID
 * @param section_id 播放的片段ID
 * @param volume 音量级别（0-0x80）
 * @param play_mode 播放模式：0停止，1暂停，2播放
 * @return 操作结果，如#DGUS_OK
 */
DGUS_RETURN dgus_play_sound(uint8_t sound_id, uint8_t section_id, uint8_t volume, uint8_t play_mode) {
  dgus_cmd_music m = {
    .start_id = sound_id,
    .section_id = section_id,
    .volume = volume,
    .play_mode = play_mode
  };
  return dgus_set_var8(MusicPlaySet, (uint8_t *)&m, sizeof(m));
}

/**
 * @brief 设置音量
 * 
 * @param volume 音量级别（0-255）
 * @return 操作结果，如#DGUS_OK
 */
DGUS_RETURN dgus_set_volume(uint8_t volume) {
  uint16_t vol = (uint16_t)volume << 8;
  return dgus_set_var8(MusicPlaySet + 1, (uint8_t *)&vol, 2);
}

/**
 * @brief 获取当前音量
 * 
 * @param volume 用于存储音量值的指针（0-255）
 * @return 操作结果，如#DGUS_OK
 */
DGUS_RETURN dgus_get_volume(uint8_t *volume) {
  dgus_cmd_music m;
  DGUS_RETURN r = dgus_get_var8(MusicPlaySet, (uint8_t *)&m, sizeof(m));
  if (r != DGUS_OK)
    return r;

  *volume = m.volume;
  return DGUS_OK;
}

/**
 * @brief 设置实时时钟
 * 
 * 此函数目前尚未完全实现，仅返回0
 * 
 * @param icon_addr 时钟图标的地址
 * @param val 时钟值
 * @return 操作结果，如#DGUS_OK
 */
DGUS_RETURN dgus_set_rtc(uint16_t icon_addr, uint8_t val) {
  return DGUS_OK;
}
/**
 * @brief 获取实时时钟
 * 
 * 此函数目前尚未完全实现，仅返回0
 * 
 * @param icon_addr 时钟图标的地址
 * @param val 用于存储时钟值的指针
 * @return 操作结果，如#DGUS_OK
 */
DGUS_RETURN dgus_get_rtc(uint16_t icon_addr, uint8_t val) {
  return DGUS_OK;
}

/**
 * @brief 设置显示屏亮度
 * 
 * @param brightness 亮度值（0x0-0x64）
 * @return 操作结果，如#DGUS_OK
 */
DGUS_RETURN dgus_set_brightness(uint8_t brightness) {
  uint16_t delay = 1000;
  dgus_cmd_led_config l = {
    .dim_wait_ms = SWP16(delay),
    .backlight_brightness = brightness,
    .backlight_brightness_running = brightness
  };
  return dgus_set_var8(LedConfig, (uint8_t *)&l, sizeof(l));
}

/**
 * @brief 获取显示屏当前亮度
 * 
 * @param brightness 用于存储亮度值的指针（0x0-0x64）
 * @return 操作结果，如#DGUS_OK
 */
DGUS_RETURN dgus_get_brightness(uint8_t *brightness) {
  dgus_cmd_led_config l;
  DGUS_RETURN r = dgus_get_var8(LedConfig, (uint8_t *)&l, sizeof(l));
  if (r != DGUS_OK)
    return r;

  *brightness = l.backlight_brightness;
  return DGUS_OK;
}

/**
 * @brief 读取系统配置信息
 * 
 * @param config 用于存储系统配置信息的指针
 * @return 操作结果，如#DGUS_OK
 */
DGUS_RETURN dgus_get_system_config(dgus_cmd_system_config *config) {
  DGUS_RETURN r = dgus_get_var8(SystemConfig, (uint8_t *)config, sizeof(dgus_cmd_system_config));
  
  if (r != DGUS_OK)
    return r;

  return DGUS_OK;
}

/**
 * @brief 重置DGUS显示屏
 * 
 * @param full_reset 0表示软重置，1表示硬重置（包括T5芯片、NAND和所有外设）
 * @return 操作结果，如#DGUS_OK
 */
DGUS_RETURN dgus_system_reset(uint8_t full_reset) {
  uint32_t r = SWP32(DGUS_RESET);

  if (full_reset)
    r = SWP32(DGUS_RESET_HARD);

  return dgus_set_var8(SystemReset, (uint8_t *)&r, sizeof(r));
}
