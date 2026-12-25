#ifndef SPI_HPP_
#define SPI_HPP_

#include "HARDWARE_TOP.hpp"
#include "mcu_config_map.hpp"
#include "GPIO.hpp"
#include <vector>

struct SPI_GpioInit
{
    GPIO_TypeDef *Port = nullptr;
    GPIO_InitTypeDef Init{};
};

// SDK 本地配置，SPIx_Init 按字段分帧下发
struct SPI_InitConfig
{
    u8 Instance{};
    bool Enable = false;
    SPI_InitTypeDef Init{};
    SPI_GpioInit SCK;
    SPI_GpioInit MOSI;
    SPI_GpioInit MISO;
    SPI_GpioInit CS;
};

struct SPI_Pin_Config
{
    u32 Port;
    GPIO_InitTypeDef Init;
};

enum SPI_Config_Data
{
    SPI_Init_Base = 1,
    SPI_Init_Ext,
    SPI_SCK_GPIO,
    SPI_MOSI_GPIO,
    SPI_MISO_GPIO,
    SPI_En,
    SPI_Off
};

struct SPI_Config_Header
{
    u16 Can_Id;
    u16 Len;
    u16 Flag;
    u8 CRC8;
    u8 Cmd;
    u8 Instance;
    u8 Item;
};

static_assert(sizeof(SPI_Config_Header) == 10, "SPI header size mismatch");
static_assert(sizeof(SPI_InitTypeDef) == 88 && sizeof(SPI_Pin_Config) == 24, "SPI HAL layout mismatch");

class SPI
{
    // 同一条总线的两帧分别入包，不能把结构体之间的填充发出去
    struct SPI_GPIO_Config
    {
        SPI_Config_Header Enable;
        GPIO_Data GPIO;
    };
    std::vector<SPI_GPIO_Config> Pending_Config;
public:
    int Get_Yaml_And_Init(shared_ptr<Device_class> Device, YAML::Node One_Node);
    void Send_Config(Robot_Hardware &Robot, const shared_ptr<Device_class> &Device);
    int SPIx_Init(const shared_ptr<Device_class> &Device, const SPI_InitConfig *Config);
};

#endif
