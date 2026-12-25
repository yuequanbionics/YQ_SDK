#ifndef SPI_CUSTOM_HPP_
#define SPI_CUSTOM_HPP_

#include "HARDWARE_TOP.hpp"

enum SPI_Data_Mode
{
    SPI_TransmitReceive,  // 同时收发, 从第一个字节开始取数
    SPI_WriteRead         // 先写后读, 写完后再取数
};

// 请求只带 Tx_Len 个字节, 读阶段由 MCU 补时钟
struct SPI_Data
{
    u16 Can_Id;
    u16 Len;
    u16 Flag;
    u16 Tx_Len;
    u16 Rx_Len;
    u8 Mode;
    u8 Data[256];
};

// 纯发送也返回 Rx_Len 字段, 让 SDK 能收到传输完成通知
struct SPI_Reply
{
    u16 Can_Id;
    u16 Len;
    u16 Flag;
    u16 Rx_Len;
    u8 Data[256];
};

struct SPI_Custom
{
    int (*Custom_Msg_CallBack)(volatile u8 *) = nullptr;
};

int SPI_Custom_Init(shared_ptr<Device_class> Device, YAML::Node *Node);
int SPI_Custom_CallBack_F(shared_ptr<Device_class> Device, u8 *Msg);
void SPI_Custom_Delete_F(void *Device_Private_Class);

#endif
