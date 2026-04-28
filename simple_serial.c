/**
 * @file simple_serial.c
 * @brief 简单的串口抽象层实现
 * @author Barry Carter
 * @date 01 Jan 2021
 * 
 * 这是一个简化的串口抽象层实现，用于替代 libserialport 库。
 * 提供基本的串口读写功能。
 */

#include "simple_serial.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <termios.h>
#include <errno.h>
#include <sys/select.h>
#include <sys/ioctl.h>  // 添加 ioctl 支持

/**
 * @brief 根据名称获取串口
 * @param port_name 串口名称
 * @param port_ptr 串口指针的指针
 * @return SP_OK 成功，其他值失败
 */
int sp_get_port_by_name(const char *port_name, sp_port **port_ptr) {
    if (!port_name || !port_ptr) {
        return SP_ERR_FAIL;
    }
    
    // 分配内存
    sp_port *port = (sp_port *)malloc(sizeof(sp_port));
    if (!port) {
        return SP_ERR_FAIL;
    }
    
    // 复制名称
    port->name = strdup(port_name);
    if (!port->name) {
        free(port);
        return SP_ERR_FAIL;
    }
    
    port->fd = -1;
    *port_ptr = port;
    return SP_OK;
}

/**
 * @brief 打开串口
 * @param port 串口指针
 * @param mode 打开模式
 * @return SP_OK 成功，其他值失败
 */
int sp_open(sp_port *port, int mode) {
    if (!port) {
        return SP_ERR_FAIL;
    }
    
    // 打开串口
    port->fd = open(port->name, O_RDWR | O_NOCTTY | O_NONBLOCK);
    if (port->fd < 0) {
        fprintf(stderr, "无法打开串口 %s: %s\n", port->name, strerror(errno));
        return SP_ERR_FAIL;
    }
    
    // 配置串口
    struct termios tty;
    if (tcgetattr(port->fd, &tty) != 0) {
        close(port->fd);
        port->fd = -1;
        return SP_ERR_FAIL;
    }
    
    // 设置基本配置
    tty.c_cflag &= ~PARENB;  // 无校验位
    tty.c_cflag &= ~CSTOPB;  // 1个停止位
    tty.c_cflag &= ~CSIZE;
    tty.c_cflag |= CS8;      // 8个数据位
    tty.c_cflag &= ~CRTSCTS; // 无硬件流控
    tty.c_cflag |= CREAD | CLOCAL; // 启用接收，本地连接
    
    tty.c_lflag &= ~ICANON;  // 非规范模式
    tty.c_lflag &= ~ECHO;    // 禁用回显
    tty.c_lflag &= ~ECHOE;   // 禁用回显擦除
    tty.c_lflag &= ~ECHONL;  // 禁用换行回显
    tty.c_lflag &= ~ISIG;    // 禁用信号
    
    tty.c_iflag &= ~(IXON | IXOFF | IXANY); // 禁用软件流控
    tty.c_iflag &= ~(IGNBRK | BRKINT | PARMRK | ISTRIP | INLCR | IGNCR | ICRNL); // 禁用特殊处理
    
    tty.c_oflag &= ~OPOST;   // 禁用输出处理
    tty.c_oflag &= ~ONLCR;   // 禁用换行转换
    
    tty.c_cc[VTIME] = 0;     // 读取超时时间（0.1秒为单位）
    tty.c_cc[VMIN] = 0;      // 最小读取字符数
    
    if (tcsetattr(port->fd, TCSANOW, &tty) != 0) {
        close(port->fd);
        port->fd = -1;
        return SP_ERR_FAIL;
    }
    
    return SP_OK;
}

/**
 * @brief 关闭串口
 * @param port 串口指针
 */
void sp_close(sp_port *port) {
    if (!port) {
        return;
    }
    
    if (port->fd >= 0) {
        close(port->fd);
        port->fd = -1;
    }
    
    if (port->name) {
        free(port->name);
        port->name = NULL;
    }
}

/**
 * @brief 设置串口波特率
 * @param port 串口指针
 * @param baudrate 波特率
 * @return SP_OK 成功，其他值失败
 */
int sp_set_baudrate(sp_port *port, int baudrate) {
    if (!port || port->fd < 0) {
        return SP_ERR_FAIL;
    }
    
    struct termios tty;
    if (tcgetattr(port->fd, &tty) != 0) {
        return SP_ERR_FAIL;
    }
    
    speed_t speed;
    switch (baudrate) {
        case 9600:    speed = B9600;    break;
        case 19200:   speed = B19200;   break;
        case 38400:   speed = B38400;   break;
        case 57600:   speed = B57600;   break;
        case 115200:  speed = B115200;  break;
        case 230400:  speed = B230400;  break;
        case 460800:  speed = B460800;  break;
        case 500000:  speed = B500000;  break;
        case 576000:  speed = B576000;  break;
        case 921600:  speed = B921600;  break;
        case 1000000: speed = B1000000; break;
        case 1152000: speed = B1152000; break;
        case 1500000: speed = B1500000; break;
        case 2000000: speed = B2000000; break;
        case 2500000: speed = B2500000; break;
        case 3000000: speed = B3000000; break;
        case 3500000: speed = B3500000; break;
        case 4000000: speed = B4000000; break;
        default:
            fprintf(stderr, "不支持的波特率: %d\n", baudrate);
            return SP_ERR_FAIL;
    }
    
    cfsetispeed(&tty, speed);
    cfsetospeed(&tty, speed);
    
    if (tcsetattr(port->fd, TCSANOW, &tty) != 0) {
        return SP_ERR_FAIL;
    }
    
    return SP_OK;
}

/**
 * @brief 获取等待读取的字节数
 * @param port 串口指针
 * @return 等待读取的字节数
 */
uint8_t sp_input_waiting(sp_port *port) {
    if (!port || port->fd < 0) {
        return 0;
    }
    
    int bytes;
    if (ioctl(port->fd, FIONREAD, &bytes) < 0) {
        return 0;
    }
    
    return (bytes > 255) ? 255 : (uint8_t)bytes;
}

/**
 * @brief 非阻塞读取数据
 * @param port 串口指针
 * @param buf 数据缓冲区
 * @param count 要读取的字节数
 * @return 实际读取的字节数
 */
int sp_nonblocking_read(sp_port *port, void *buf, size_t count) {
    if (!port || port->fd < 0 || !buf) {
        return 0;
    }
    
    ssize_t result = read(port->fd, buf, count);
    if (result < 0) {
        if (errno == EAGAIN || errno == EWOULDBLOCK) {
            return 0;  // 没有数据可用
        }
        return 0;  // 读取错误
    }
    
    return (int)result;
}

/**
 * @brief 阻塞写入数据
 * @param port 串口指针
 * @param data 数据缓冲区
 * @param count 要写入的字节数
 * @param timeout_ms 超时时间（毫秒）
 * @return 实际写入的字节数
 */
int sp_blocking_write(sp_port *port, const void *data, size_t count, unsigned int timeout_ms) {
    if (!port || port->fd < 0 || !data) {
        return 0;
    }
    
    fd_set writefds;
    struct timeval timeout;
    
    FD_ZERO(&writefds);
    FD_SET(port->fd, &writefds);
    
    timeout.tv_sec = timeout_ms / 1000;
    timeout.tv_usec = (timeout_ms % 1000) * 1000;
    
    // 等待可写
    int result = select(port->fd + 1, NULL, &writefds, NULL, &timeout);
    if (result <= 0) {
        return 0;  // 超时或错误
    }
    
    // 写入数据
    ssize_t written = write(port->fd, data, count);
    if (written < 0) {
        return 0;
    }
    
    return (int)written;
}

/**
 * @brief 设置数据位
 * @param port 串口指针
 * @param bits 数据位数
 * @return SP_OK 成功，其他值失败
 */
int sp_set_bits(sp_port *port, int bits) {
    if (!port || port->fd < 0) {
        return SP_ERR_FAIL;
    }
    
    struct termios tty;
    if (tcgetattr(port->fd, &tty) != 0) {
        return SP_ERR_FAIL;
    }
    
    tty.c_cflag &= ~CSIZE;
    if (bits == 8) {
        tty.c_cflag |= CS8;
    } else if (bits == 7) {
        tty.c_cflag |= CS7;
    } else {
        return SP_ERR_FAIL;
    }
    
    if (tcsetattr(port->fd, TCSANOW, &tty) != 0) {
        return SP_ERR_FAIL;
    }
    
    return SP_OK;
}

/**
 * @brief 设置停止位
 * @param port 串口指针
 * @param stopbits 停止位数
 * @return SP_OK 成功，其他值失败
 */
int sp_set_stopbits(sp_port *port, int stopbits) {
    if (!port || port->fd < 0) {
        return SP_ERR_FAIL;
    }
    
    struct termios tty;
    if (tcgetattr(port->fd, &tty) != 0) {
        return SP_ERR_FAIL;
    }
    
    if (stopbits == 1) {
        tty.c_cflag &= ~CSTOPB;
    } else if (stopbits == 2) {
        tty.c_cflag |= CSTOPB;
    } else {
        return SP_ERR_FAIL;
    }
    
    if (tcsetattr(port->fd, TCSANOW, &tty) != 0) {
        return SP_ERR_FAIL;
    }
    
    return SP_OK;
}

/**
 * @brief 设置校验位
 * @param port 串口指针
 * @param parity 校验类型
 * @return SP_OK 成功，其他值失败
 */
int sp_set_parity(sp_port *port, int parity) {
    if (!port || port->fd < 0) {
        return SP_ERR_FAIL;
    }
    
    struct termios tty;
    if (tcgetattr(port->fd, &tty) != 0) {
        return SP_ERR_FAIL;
    }
    
    switch (parity) {
        case SP_PARITY_NONE:
            tty.c_cflag &= ~PARENB;
            break;
        case SP_PARITY_ODD:
            tty.c_cflag |= PARENB;
            tty.c_cflag |= PARODD;
            break;
        case SP_PARITY_EVEN:
            tty.c_cflag |= PARENB;
            tty.c_cflag &= ~PARODD;
            break;
        default:
            return SP_ERR_FAIL;
    }
    
    if (tcsetattr(port->fd, TCSANOW, &tty) != 0) {
        return SP_ERR_FAIL;
    }
    
    return SP_OK;
}

/**
 * @brief 设置流控
 * @param port 串口指针
 * @param flowcontrol 流控类型
 * @return SP_OK 成功，其他值失败
 */
int sp_set_flowcontrol(sp_port *port, int flowcontrol) {
    if (!port || port->fd < 0) {
        return SP_ERR_FAIL;
    }
    
    struct termios tty;
    if (tcgetattr(port->fd, &tty) != 0) {
        return SP_ERR_FAIL;
    }
    
    switch (flowcontrol) {
        case SP_FLOWCONTROL_NONE:
            tty.c_cflag &= ~CRTSCTS;
            tty.c_iflag &= ~(IXON | IXOFF | IXANY);
            break;
        case SP_FLOWCONTROL_RTSCTS:
            tty.c_cflag |= CRTSCTS;
            break;
        case SP_FLOWCONTROL_XONXOFF:
            tty.c_iflag |= (IXON | IXOFF | IXANY);
            tty.c_cflag &= ~CRTSCTS;
            break;
        default:
            return SP_ERR_FAIL;
    }
    
    if (tcsetattr(port->fd, TCSANOW, &tty) != 0) {
        return SP_ERR_FAIL;
    }
    
    return SP_OK;
}