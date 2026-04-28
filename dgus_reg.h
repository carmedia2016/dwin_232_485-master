#pragma once
/**
 * @file dgus_reg.h
 * @author Barry Carter
 * @date 01 Jan 2021
 * @brief DGUS II LCD驱动寄存器和控制定义
 *
 */

#include <stdint.h>

#define member_size(type, member) sizeof(((type *)0)->member)  /**< 获取结构体成员大小 */
#define SWP16(pt) (pt>>8) | (pt<<8)                            /**< 交换XY字节为YX */
#define SWP32(i) ((i&0xff000000)>>24)| ((i&0xff0000)>>8) | ((i&0xff00)<<8) | ((i&0xff)<<24) /**< 交换32位整数的所有字节为小端顺序 */


/* 基地址和硬编码变量 */
#define    PIC_SET_PAGE_BASE    ((unsigned long)0x5A010000)  /**< 页面切换的基地址 */
#define    DGUS_RESET           ((unsigned long)0x55AA5AA5)  /**< T5的魔术复位命令 */
#define    DGUS_RESET_HARD      ((unsigned long)0x55AA5A5A) /**< T5和所有板载外设的魔术复位命令 */

/* 命令地址。REG是8位，VAR命令通常是16位 */
/**
 * @brief 命令和变量的地址
 */
enum command {
    DGUS_CMD_REG_W = 0x80, /**< 寄存器写命令 */
    DGUS_CMD_REG_R,        /**< 寄存器读命令 */
    DGUS_CMD_VAR_W,        /**< 变量写命令 */
    DGUS_CMD_VAR_R,        /**< 变量读命令 */
    DGUS_CMD_CURVE_W       /**< 曲线写命令 */
};

#define DGUS_RETURN uint8_t /**< 定义函数的返回状态 */

/**
 * @brief DGUS_RETURN 对异步请求（如dgus_request_var()）的响应
 */
#define DGUS_OK                       0   /**< 一切正常 */
#define DGUS_TIMEOUT                  1   /**< 等待OK超时 */
#define DGUS_ERROR                    2   /**< 未指定的严重错误 */
#define DGUS_CURVE_BUFFER_FULL        10  /**< 无法向此缓冲区追加更多数据 */
#define DGUS_CURVE_CHANNEL_NOT_FOUND  11  /**< 曲线通道0-7未初始化或未找到 */


/**
 * @brief VAR寄存器的布局
 */
enum dgus_cmd_reg { // 字大小的寄存器
    DeviceId = 0x00,               /**< 设备ID */
    SystemReset = 0x04,            /**< 系统复位 */
    OsUpdateCmd = 0x06,            /**< 操作系统更新命令 */
    NorFlashRWCmd = 0x08,          /**< NOR Flash读写命令 */
    Reserved0C = 0x0C,             /**< 保留 */
    Ver = 0x0F,                    /**< 版本信息 */
    Rtc = 0x10,                    /**< 实时时钟 */
    PicPage = 0x14,                /**< 图片页面 */
    GuiStatus = 0x15,              /**< GUI状态 */
    TpStatus = 0x16,               /**< 触摸屏状态 */
    Reserved1A = 0x1A,             /**< 保留 */
    Vcc = 0x30,                    /**< 电源电压 */
    Led = 0x31,                    /**< LED控制 */
    Adc01 = 0x32,                  /**< ADC01 */
    Reserved34 = 0x34,             /**< 保留 */
    FolderName = 0x7C,             /**< 文件夹名称，最大8个字符，如"DWIN_SET" */
    SystemConfig = 0x80,           /**< 系统配置 */
    LedConfig = 0x82,              /**< LED配置 */
    PicSetPage = 0x84,             /**< 图片设置页面 */
    Pwm0Set = 0x86,                /**< PWM0设置 */
    Reserved88 = 0x88,             /**< 保留 */
    Pwm0Out = 0x92,                /**< PWM0输出 */
    Reserved93 = 0x93,             /**< 保留 */
    RTCSet = 0x9C,                 /**< RTC设置 */
    MusicPlaySet = 0xA0,           /**< 音乐播放设置 */
    BmpDownloadNotSupported = 0xA2,/**< BMP下载（不支持） */
    JpegDownload = 0xA6,           /**< JPEG下载 */
    NANDFlashRWCmd = 0xAA,         /**< NAND Flash读写命令 */
    TouchControl = 0xB0,           /**< 触摸控制 */
    SimTouchControl = 0xD4,        /**< 模拟触摸控制 */
    PointerOverlay = 0xD8,         /**< 指针叠加 */
    ReservedDC = 0xDC,             /**< 保留 */
    CrcMemoryCheck = 0xE0,         /**< CRC内存检查 */
    ReservedE2 = 0xE2,             /**< 保留 */
    MusicStreaming = 0xF0,         /**< 音乐流 */
    PaintingInterface = 0xF4,      /**< 绘画界面 */
    DcsBusData = 0x100,            /**< DCS总线数据 */
    Undefined200 = 0x200,           /**< 未定义 */
    Curve = 0x300,                 /**< 曲线 */
    Reserved380 = 0x380,           /**< 保留 */
};

/**
 * @brief 控件在显示屏左上角的x,y位置
 */
typedef struct __attribute__((packed)) dgus_control_position {
    uint16_t x;                     /**< x坐标 */
    uint16_t y;                     /**< y坐标 */
} dgus_control_position;        /**< 控件的xy位置 */

/**
 * @brief 控件的位置和大小
 */
typedef struct __attribute__((packed)) dgus_control_size {
    uint16_t x_top;                 /**< 左上角x坐标 */
    uint16_t y_top;                 /**< 左上角y坐标 */
    uint16_t x_bottom;              /**< 右下角x坐标 */
    uint16_t y_bottom;              /**< 右下角y坐标 */
} dgus_control_size;            /**< 控件的xy位置和大小 */

/* 控件特定结构 */


typedef struct __attribute__((packed)) var_icon {
    uint16_t vp;                   /**< 变量地址 */
    uint16_t x;                    /**< x坐标 */
    uint16_t y;                    /**< y坐标 */
    uint16_t v_min;                /**< 变量最小值 */
    uint16_t v_max;                /**< 变量最大值 */
    uint16_t icon_min;             /**< 图标最小值 */
    uint16_t icon_max;             /**< 图标最大值 */
    uint8_t icon_lib;              /**< 图标库 */
    uint8_t mode;                  /**< 模式 */
    uint8_t layer_mode;            /**< 图层模式 */
    uint8_t icon_gamma;            /**< 图标伽马值 */
    uint8_t pic_gamma;             /**< 图片伽马值 */
    uint8_t filter_set;            /**< 滤镜设置 */
} var_icon; /**< 图标数据 */

typedef struct __attribute__((packed)) animation_icon {
    uint16_t vp;                   /**< 变量地址 */
    uint16_t x;                    /**< x坐标 */
    uint16_t y;                    /**< y坐标 */
    uint16_t reset_icon;           /**< 重置图标 */
    uint16_t v_stop;               /**< 停止值 */
    uint16_t v_start;              /**< 起始值 */
    uint16_t icon_stop;            /**< 停止图标 */
    uint16_t icon_start;           /**< 起始图标 */
    uint16_t icon_end;             /**< 结束图标 */
    uint8_t icon_lib;              /**< 图标库 */
    uint8_t mode;                  /**< 模式 */
    uint8_t layer_mode;            /**< 图层模式 */
    uint8_t icon_gamma;            /**< 图标伽马值 */
    uint8_t pic_gamma;             /**< 图片伽马值 */
    uint8_t time;                  /**< 时间 */
    uint8_t display_mode;          /**< 显示模式 */
    uint8_t filter_set;            /**< 滤镜设置 */
} animation_icon; /**< 动画图标数据 */

typedef struct __attribute__((packed)) slider_display {
    uint16_t vp;                   /**< 变量地址 */
    uint16_t v_begin;              /**< 变量起始值 */
    uint16_t v_end;                /**< 变量结束值 */
    uint16_t x_begin;              /**< x起始坐标 */
    uint16_t x_end;                /**< x结束坐标 */
    uint16_t icon_id;              /**< 图标ID */
    uint16_t y;                    /**< y坐标 */
    uint8_t x_adj;                 /**< x调整 */
    uint8_t mode;                  /**< 模式 */
    uint8_t icon_lib;              /**< 图标库 */
    uint8_t icon_mode;             /**< 图标模式 */
    uint8_t vp_data_mode;          /**< 变量数据模式 */
    uint8_t layer_mode;            /**< 图层模式 */
    uint8_t icon_gamma;            /**< 图标伽马值 */
    uint8_t pic_gamma;             /**< 图片伽马值 */
    uint8_t filter_set;            /**< 滤镜设置 */
} slider_display; /**< 滑块数据 */

typedef struct __attribute__((packed)) artistic_var {
    uint16_t vp;                   /**< 变量地址 */
    uint16_t x;                    /**< x坐标 */
    uint16_t y;                    /**< y坐标 */
    uint16_t icon_0;               /**< 图标0 */
    uint8_t icon_lib;              /**< 图标库 */
    uint8_t icon_mode;             /**< 图标模式 */
    uint8_t integer_digits;        /**< 整数位数 */
    uint8_t decimal_digits;        /**< 小数位数 */
    uint8_t vp_mode;               /**< 变量模式 */
    uint8_t alignment;             /**< 对齐方式 */
    uint8_t layer_mode;            /**< 图层模式 */
    uint8_t icon_gamma;            /**< 图标伽马值 */
    uint8_t pic_gamma;             /**< 图片伽马值 */
    uint8_t filter_set;            /**< 滤镜设置 */
} artistic_var; /**< 艺术变量数据 */

typedef struct __attribute__((packed)) image_animation {
    uint16_t zero;                 /**< 保留，值为0 */
    uint16_t pic_begin;            /**< 图片起始值 */
    uint16_t pic_end;              /**< 图片结束值 */
    uint8_t frame_time;            /**< 帧时间 */
    uint8_t icl_Lib_id;            /**< 图标库ID */
    uint8_t pic_end_exp;           /**< 图片结束扩展 */
    uint8_t reserved[16];          /**< 保留 */
} image_animation; /**< 图像动画数据 */


typedef struct __attribute__((packed)) icon_rotation {
    uint16_t vp;                   /**< 变量地址 */
    uint16_t icon_id;              /**< 图标ID */
    uint16_t icon_xc;              /**< 图标中心点x坐标 */
    uint16_t icon_yc;              /**< 图标中心点y坐标 */
    uint16_t xc;                   /**< 中心点x坐标 */
    uint16_t yc;                   /**< 中心点y坐标 */
    uint16_t v_begin;              /**< 变量起始值 */
    uint16_t v_end;                /**< 变量结束值 */
    uint16_t al_begin;             /**< 角度起始值 */
    uint16_t al_end;               /**< 角度结束值 */
    uint8_t vp_mode;               /**< 变量模式 */
    uint8_t lib_id;                /**< 库ID */
    uint8_t mode;                  /**< 模式 */
} icon_rotation; /**< 图标旋转数据 */

typedef struct __attribute__((packed)) bit_var_icon {
    uint16_t vp;                   /**< 变量地址 */
    uint16_t vp_aux;               /**< 辅助变量地址 */
    uint8_t display_mode;          /**< 显示模式 */
    uint8_t move_mode;             /**< 移动模式 */
    uint8_t icon_mode;             /**< 图标模式 */
    uint8_t icon_lib;              /**< 图标库 */
    uint16_t icon_0_s;             /**< 图标0起始值 */
    uint16_t icon_0_e;             /**< 图标0结束值 */
    uint16_t icon_1_s;             /**< 图标1起始值 */
    uint16_t icon_1_e;             /**< 图标1结束值 */
    uint16_t x;                    /**< x坐标 */
    uint16_t y;                    /**< y坐标 */
    uint16_t dismove;              /**< 移动距离 */
    uint16_t reserved;             /**< 保留 */
} bit_var_icon; /**< 位变量图标数据 */

typedef struct __attribute__((packed)) data_var {
    uint16_t vp;                   /**< 变量地址 */
    uint16_t x;                    /**< x坐标 */
    uint16_t y;                    /**< y坐标 */
    uint16_t colour;               /**< 颜色 */
    uint8_t lib_id;                /**< 库ID */
    uint8_t font_width;            /**< 字体宽度 */
    uint8_t alignment;             /**< 对齐方式 */
    uint8_t integer_digits;        /**< 整数位数 */
    uint8_t decimal_digits;        /**< 小数位数 */
    uint8_t vp_mode;               /**< 变量模式 */
    uint8_t len_unit;              /**< 单位长度 */
    uint8_t string_unit[];         /**< 字符串单位 */
} data_var; /**< 数据变量数据 */


typedef struct __attribute__((packed)) rtc_display_digital {
    uint16_t zero;                 /**< 保留，值为0 */
    uint16_t x;                    /**< x坐标 */
    uint16_t y;                    /**< y坐标 */
    uint16_t colour;               /**< 颜色 */
    uint8_t lib_id;                /**< 库ID */
    uint8_t font_width;            /**< 字体宽度 */
    uint8_t string_code[];         /**< 字符串代码，最大15个字符 */
} rtc_display_digital; /**< 数字RTC显示数据 */

typedef struct __attribute__((packed)) rtc_display_analogue {
    uint16_t one;                  /**< 保留，值为0x0001 */
    uint16_t x;                    /**< x坐标 */
    uint16_t y;                    /**< y坐标 */
    uint16_t icon_hour;            /**< 时针图标 */
    uint32_t icon_hour_central;    /**< 时针中心点 */
    uint16_t icon_minute;          /**< 分针图标 */
    uint32_t icon_minute_central;  /**< 分针中心点 */
    uint16_t icon_second;          /**< 秒针图标 */
    uint32_t icon_second_central;  /**< 秒针中心点 */
    uint8_t lib_id;                /**< 库ID */
    uint8_t reserved;              /**< 保留 */
} rtc_display_analogue; /**< 模拟RTC显示数据 */

typedef struct __attribute__((packed)) hex_data {
    uint16_t vp;                   /**< 变量地址 */
    uint16_t x;                    /**< x坐标 */
    uint16_t y;                    /**< y坐标 */
    uint8_t mode;                  /**< 模式 */
    uint8_t lib_id;                /**< 库ID */
    uint8_t font_x;                /**< 字体x大小 */
    uint8_t string_code[];         /**< 字符串代码，最大15个字符 */
} hex_data; /**< 十六进制数据 */

typedef struct __attribute__((packed)) roll_text {
    uint16_t vp;                   /**< 变量地址 */
    uint8_t rolling_mode;          /**< 滚动模式 */
    uint8_t rolling_distance_px;   /**< 滚动距离（像素） */
    uint8_t adjust_mode;           /**< 调整模式 */
    uint8_t reserved_00;           /**< 保留 */
    uint16_t colour;               /**< 颜色 */
    uint16_t x_start;              /**< x起始坐标 */
    uint16_t y_start;              /**< y起始坐标 */
    uint16_t x_end;                /**< x结束坐标 */
    uint16_t y_end;                /**< y结束坐标 */
    uint8_t font_0_id;             /**< 字体0 ID */
    uint8_t font_1_id;             /**< 字体1 ID */
    uint8_t font_x_dots;           /**< 字体x点阵 */
    uint8_t font_y_dots;           /**< 字体y点阵 */
    uint8_t encode_mode;           /**< 编码模式 */
    uint8_t text_distance_px;      /**< 文本距离（像素） */
    uint32_t reserved;             /**< 保留 */
} roll_text; /**< 滚动文本数据 */

typedef struct __attribute__((packed)) data_window {
    uint16_t vp;                   /**< 变量地址 */
    uint8_t v_min;                 /**< 变量最小值 */
    uint8_t v_max;                 /**< 变量最大值 */
    uint8_t integer_digits;        /**< 整数位数 */
    uint8_t decimal_digits;        /**< 小数位数 */
    uint8_t data_num;              /**< 数据数量 */
    uint8_t mode;                  /**< 模式 */
    uint16_t x;                    /**< x坐标 */
    uint16_t y;                    /**< y坐标 */
    uint16_t adjust_step;          /**< 调整步长 */
    uint8_t font_x_dots;           /**< 字体x点阵 */
    uint8_t font_y_dots;           /**< 字体y点阵 */
    uint16_t colour;               /**< 颜色 */
    uint8_t font_x_dots1;          /**< 字体x点阵1 */
    uint8_t font_y_dots1;          /**< 字体y点阵1 */
    uint16_t colour1;              /**< 颜色1 */
    uint16_t reserved;             /**< 保留 */
} data_window; /**< 数据窗口数据 */

typedef struct __attribute__((packed)) basic_graphic {
    uint16_t vp;                   /**< 变量地址 */
    uint8_t area[8];               /**< 区域 */
    uint8_t dashed_line_enable;    /**< 虚线启用 */
    uint8_t dash_set[4];           /**< 虚线设置 */
    uint8_t pixel_scale[13];       /**< 像素缩放 */
} basic_graphic; /**< 基本图形数据 */

typedef struct __attribute__((packed)) zone_rolling {
    uint16_t x_start;              /**< x起始坐标 */
    uint16_t y_start;              /**< y起始坐标 */
    uint16_t x_end;                /**< x结束坐标 */
    uint16_t y_end;                /**< y结束坐标 */
    uint16_t distance_move;        /**< 移动距离 */
    uint16_t mode_move;            /**< 移动模式 */
} zone_rolling; /**< 区域滚动数据 */

typedef struct __attribute__((packed)) qr_code {
    uint16_t vp;                   /**< 变量地址 */
    uint16_t x;                    /**< x坐标 */
    uint16_t y;                    /**< y坐标 */
    uint16_t unit_pixels;          /**< 单位像素 */
    uint8_t fix_mode;              /**< 修复模式 */
    uint8_t reserved_0;            /**< 保留 */
} qr_code; /**< QR码数据 */

typedef struct __attribute__((packed)) area_brightness {
    uint16_t vp;                   /**< 变量地址 */
    uint16_t x_start;              /**< x起始坐标 */
    uint16_t y_start;              /**< y起始坐标 */
    uint16_t x_end;                /**< x结束坐标 */
    uint16_t y_end;                /**< y结束坐标 */
} area_brightness; /**< 区域亮度数据 */
