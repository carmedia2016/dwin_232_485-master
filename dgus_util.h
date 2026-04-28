#pragma once
/**
 * @file dgus_util.h
 * @author Barry Carter
 * @date 01 Jan 2021
 * @brief DGUS II LCD驱动实用工具函数
 */
#include <stddef.h>
#include <stdint.h>
#include "dgus_reg.h"
#include "dgus.h"

#ifdef __cplusplus
extern "C" {
#endif
/**
 * @brief 音乐命令寄存器的布局
 */
typedef struct __attribute__((packed)) dgus_cmd_music {
    uint8_t start_id;                     /**< 开始播放的Wav ID */
    uint8_t section_id;                   /**< 播放的段ID */
    uint8_t volume;                       /**< 播放音量 0-0x80 */
    uint8_t play_mode;                    /**< 播放模式：0停止，1暂停，2播放 */
} dgus_cmd_music;                       /**< 音乐命令结构体 */

/**
 * @brief 亮度LED配置
 */
typedef struct __attribute__((packed)) dgus_cmd_led_config {
    uint8_t backlight_brightness_running; /**< 非空闲状态下的亮度 (0x0- 0x64) */
    uint8_t backlight_brightness;         /**< 空闲状态下的亮度 (0x0- 0x64) */
    uint16_t dim_wait_ms;                 /**< 进入空闲状态前的等待时间 /5ms */
} dgus_cmd_led_config;                  /**< LED配置结构体 */

/**
 * @brief 系统配置信息
 */
typedef struct __attribute__((packed)) dgus_cmd_system_config {  //0x80
    uint8_t read_write_mode;               /**< 0x0读取此寄存器，0x5A写入。谨慎写入数据 */
    uint8_t touch_panel_sensitivity_ro;    /**< 只读 当前触摸屏灵敏度值 */
    uint8_t touch_panel_mode_config_ro;    /**< 只读 触摸模式：常规DGUS、原始或绘画 */
    uint8_t crc_enabled: 1;                 /**< 串行通信CRC启用 */
    uint8_t music_enabled: 1;               /**< 蜂鸣器开关 (1开/0关) */
    uint8_t load_22_bin_ro: 1;              /**< 只读 加载22_.bin配置文件 */
    uint8_t var_auto_upload: 1;             /**< 自动上传的全局控制。控制自动上传是否禁用 */
    uint8_t touch_audio_enabled: 1;         /**< 按钮按下音频的全局音频控制 */
    uint8_t backight_standby: 1;            /**< 启用或禁用背光待机模式 */
    uint8_t screen_orientation: 2;          /**< 当前屏幕方向：00=0°，01=90°，10=180°，11=270° */
} dgus_cmd_system_config;                /**< 系统配置结构体 */


/**
 * @brief 获取当前显示的页面ID编号
 * 
 * @param page 页面ID变量的指针
 * @return #DGUS_RETURN 操作结果
 */
DGUS_RETURN dgus_get_page(uint16_t *page);

/**
 * @brief 切换DGUS页面
 * 
 * @param page 页面ID
 * @return #DGUS_RETURN 操作结果
 */
DGUS_RETURN dgus_set_page(uint8_t page);

/**
 * @brief 将图标更改为指定索引值
 * 
 * @param icon_addr 图标的VP地址
 * @param val 要设置的索引值
 * @return #DGUS_RETURN 操作结果
 */
DGUS_RETURN dgus_set_icon(uint16_t icon_addr, uint8_t val);

/**
 * @brief 获取显示器当前亮度
 * 
 * @param brightness 亮度值（0-100%）
 * @return #DGUS_RETURN 操作结果
 */
DGUS_RETURN dgus_get_brightness(uint8_t *brightness);

/**
 * @brief 设置显示器亮度
 * 
 * @param brightness 亮度值（0-100%）
 * @return #DGUS_RETURN 操作结果
 */
DGUS_RETURN dgus_set_brightness(uint8_t brightness);

/**
 * @brief 获取当前音量
 * 
 * @param volume 音量指针，范围0-255
 * @return #DGUS_RETURN 操作结果
 */
DGUS_RETURN dgus_get_volume(uint8_t *volume);

/**
 * @brief 设置当前音量级别
 * 
 * @param volume 音量值，范围0-255
 * @return #DGUS_RETURN 操作结果
 */
DGUS_RETURN dgus_set_volume(uint8_t volume);

/**
 * @brief 重置DGUS显示器
 * 
 * @param full_reset 0或1。1将执行完全重置，包括T5芯片、NAND和所有外设
 * @return #DGUS_RETURN 操作结果
 */
DGUS_RETURN dgus_system_reset(uint8_t full_reset);

/**
 * @brief 读取系统配置变量
 * 
 * @param config 系统配置结构体指针
 * @return #DGUS_RETURN 操作结果
 */
DGUS_RETURN dgus_get_system_config(dgus_cmd_system_config *config);

/**
 * @brief 按ID播放存储的WAV文件
 * 
 * @param sound_id 设计器中WAV的ID
 * @param section_id 要播放的WAV段
 * @param volume 音量
 * @param play_mode 播放模式：0x0停止，0x1暂停，0x2播放 || 或要循环返回的段ID（取决于固件版本）
 * @return #DGUS_RETURN 操作结果
 */
DGUS_RETURN dgus_play_sound(uint8_t sound_id, uint8_t section_id, uint8_t volume, uint8_t play_mode);

#ifdef __cplusplus
};
#endif
