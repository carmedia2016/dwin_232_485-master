#include <dgus.h>
#include "dgusii.h"
#include <cstdio>  // 添加 printf 支持
// #include "logger_rte.h"

void dgusii::ser_send_handler_cb(const char *data, size_t len)
{
    // 在非嵌入式环境中，这个回调由主程序处理
    // serial->write((const u8 *)data, len);
}
extern "C" char *getTaskName();
uint8_t dgusii::ser_available_handler_cb()
{
    // 在非嵌入式环境中，这个回调由主程序处理
    // return serial->available();
    return 0;  // 暂时返回0，实际实现由主程序通过回调处理
}

char dgusii::ser_recv_handler_cb() {
    // 在非嵌入式环境中，这个回调由主程序处理
    // return serial->read();
    return 0;  // 暂时返回0，实际实现由主程序通过回调处理
}

void dgusii::packet_handler_cb(char *data, uint8_t cmd, uint8_t len, uint16_t addr, uint8_t bytelen)
{
    // logger.debug("packet_handler_cb");
}

void dgusii::shutdown(bool b)
{
    if (b && poweron)
    {
        set_brightness(0);
        // digitalWrite(pwrPin, LOW);  // 移除Arduino依赖
        poweron = false;
        DEBUG_PRINTF("shutdown %d\n", b);
    }
    if (!b && !poweron)
    {
        // digitalWrite(pwrPin, HIGH);  // 移除Arduino依赖
        poweron = true;
        set_brightness(80);
        DEBUG_PRINTF("shutdown %d\n", b);
    }
}

// kSerial *dgusii::serial;  // 移除Arduino串口依赖
// dgus_abi dgus = {  // 移除未定义的结构体
//         dgusii::set_var_str,
//         dgusii::set_var,
//         // dgusii::set_pvar,
//         dgusii::beep,
//         dgusii::set_page,
//         dgusii::get_page,
//         dgusii::get_var};

bool dgusii::poweron = false;
uint8_t dgusii::pwrPin = 0;
uint8_t dgusii::state = 0;
mutex_t dgusii::lock = nullptr;
