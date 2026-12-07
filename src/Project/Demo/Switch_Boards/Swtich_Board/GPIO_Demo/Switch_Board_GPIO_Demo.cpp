#include "syst.hpp"
#include "UDP.hpp"
#include "HARDWARE_TOP.hpp"
#include "Custom_TOP.hpp"
#include "Motor_TOP.hpp"
#include "Switch_Board.hpp"
#include "Auto_Set_Id.hpp"

#include <iostream>
#include <chrono>
#include <iomanip>
#include <ctime>
#include <math.h>
#include "unistd.h"
#include <filesystem>
#include "GPIO.hpp"

using namespace std;


#define A1_PORT     GPIOD
#define A2_PORT     GPIOD
#define A3_PORT     GPIOD
#define A4_PORT     GPIOD
#define A5_PORT     GPIOD
#define A6_PORT     GPIOD

#define A1_PIN      GPIO_PIN_6
#define A2_PIN      GPIO_PIN_5
#define A3_PIN      GPIO_PIN_4
#define A4_PIN      GPIO_PIN_3
#define A5_PIN      GPIO_PIN_2
#define A6_PIN      GPIO_PIN_1


static Robot_Hardware *Test_Robot;

/**
 * @brief IO_Board 设备
 */
static shared_ptr<Device_class> Switch_Board_GPIO;
static Main_B *Switch_Board_GPIO_Control;


/* Local function declaration */
static void Get_Buttons_State(const shared_ptr<Device_class>& Device, u8 *Res);

/* 用于保存读 GPIO 口的结果, 按需求自行定义 */
static u8 R_IO[32];
// static u8 W_IO[32];

#ifndef HAVE_ROS
int main(int argc, char* argv[])
#else

void ROS_Get_GPIOx_Status() {
    if (Switch_Board_GPIO_Control == nullptr || Switch_Board_GPIO == nullptr)
    {
        cerr << "Error: IO_Board Device not initialized before calling ROS_Get_GPIOx_Status!" << endl;
        return;
    }
    Get_Buttons_State(Switch_Board_GPIO, R_IO);
}

int hardware_init(const string& ADDR, const string& Config)
#endif
{
    /* 1. ------------- 初始化硬件对象 ------------- */
    Test_Robot = new Robot_Hardware();
    Test_Robot->Add_Device_Type(Switch_Board_Type, Switch_Board_Device_Init, Switch_Board_Device_CallBack_F, Switch_Board_Device_Delete_F);

    #ifndef HAVE_ROS
    const filesystem::path exe_path = filesystem::canonical("/proc/self/exe");
    const filesystem::path dir_path = exe_path.parent_path();
    std::cout << "程序所在目录: " << dir_path << std::endl;
    const string ADDR = dir_path.string() + "/../config/YAML/Demo/Switch_Boards/Switch_Board/GPIO_Demo/TOP.yaml";
    // string Config = "None";
        const string Config = R"(
    PC_IP: 192.168.3.245
    SN: asdf1234567
    Boards:
      - Id: 101

        IP: 192.168.3.243
        # Port: 19001
    )";
    #endif

    /* 2. ------------- 初始化 TOP 配置 ------------- */
    if(Test_Robot->Init_TOP(ADDR, Config) != 0)
    { 
        cout << "Init_ERR" << endl;
        return -1;
    }

    // string ADDR_OTA = "/home/toko/SP/sdk_2/config/OTA_BAG/Y_Hand_OTA";
    // Test_Robot->OTA_GO(ADDR_OTA);
    // return 0;


    /* 3. ------------- 获取 IO_Board 设备实例 ------------- */
    Switch_Board_GPIO = Test_Robot->Get_Device_For_Name("GPIO_Demo");
    Switch_Board_GPIO_Control = static_cast<Main_B*>(Test_Robot->Get_Control_Class(Switch_Board_GPIO));


    /* ------------- GPIO 配置 ------------- */
#if 0
    // 方式一: 直接初始化
    GPIO_InitTypeDef GPIO_Init_Struct = {};
    GPIO_Init_Struct.Pin = GPIO_PIN_10;
    GPIO_Init_Struct.Mode = GPIO_MODE_INPUT;
    GPIO_Init_Struct.Pull = GPIO_PULLUP;
    GPIO_Init_Struct.Speed = GPIO_SPEED_FREQ_HIGH;
    Switch_Board_GPIO_Control->m_GPIO.GPIOx_Init(Switch_Board_GPIO, GPIOA, &GPIO_Init_Struct);

    // 方式二: 调用现有接口(仅配置为输入模式)
    Switch_Board_GPIO_Control->m_GPIO.Set_GPIOx_To_Input_Mode(Switch_Board_GPIO, GPIOA, GPIO_PIN_9);
#endif

    /* 示例代码，将 PD1~PD6 配置为输入模式 */
    Switch_Board_GPIO_Control->m_GPIO.Set_GPIOx_To_Input_Mode(Switch_Board_GPIO, A6_PORT, A6_PIN);  // A6
    Switch_Board_GPIO_Control->m_GPIO.Set_GPIOx_To_Input_Mode(Switch_Board_GPIO, A5_PORT, A5_PIN);  // A5
    Switch_Board_GPIO_Control->m_GPIO.Set_GPIOx_To_Input_Mode(Switch_Board_GPIO, A4_PORT, A4_PIN);  // A4
    Switch_Board_GPIO_Control->m_GPIO.Set_GPIOx_To_Input_Mode(Switch_Board_GPIO, A3_PORT, A3_PIN);  // A3
    Switch_Board_GPIO_Control->m_GPIO.Set_GPIOx_To_Input_Mode(Switch_Board_GPIO, A2_PORT, A2_PIN);  // A2
    Switch_Board_GPIO_Control->m_GPIO.Set_GPIOx_To_Input_Mode(Switch_Board_GPIO, A1_PORT, A1_PIN);  // A1


    /* GPIO 读写接口调用示例 */
    // Switch_Board_GPIO_Control->m_GPIO.GPIOx_Read(GPIO_Demo, GPIOA, GPIO_PIN_10, 1000);
    // Switch_Board_GPIO_Control->m_GPIO.GPIOx_Write(GPIO_Demo, GPIOD, GPIO_PIN_9, GPIO_PIN_SET);

    /* ---------------- End ---------------- */



#ifndef HAVE_ROS
    // ReSharper disable CppDFAEndlessLoop
    while (true)
    // ReSharper restore CppDFAEndlessLoop
    {
#if 0
        // IO_Board_Control->m_GPIO.GPIOx_Read(IO_Board, GPIOA, GPIO_PIN_10, 1000);
        // IO_Board_Control->m_GPIO.GPIOx_Read(IO_Board, GPIOA, GPIO_PIN_9, 1000);

        Get_Buttons_State(Switch_Board_GPIO, R_IO);;

        cout << "PA10: " << R_IO[9]  << endl;
        cout << "PA9 : " << R_IO[10] << endl;
        cout << "--------" << endl;
#endif

        /* 示例代码:
         * 读取 PD1~PD6 这 6 个 GPIO 数据, 并打印 */
        Get_Buttons_State(Switch_Board_GPIO, R_IO);

        cout << "A1: " << static_cast<int>(R_IO[1])  << endl;
        cout << "A2: " << static_cast<int>(R_IO[2])  << endl;
        cout << "A3: " << static_cast<int>(R_IO[3])  << endl;
        cout << "A4: " << static_cast<int>(R_IO[4])  << endl;
        cout << "A5: " << static_cast<int>(R_IO[5])  << endl;
        cout << "A6: " << static_cast<int>(R_IO[6])  << endl;
        cout << "--------" << endl;

        usleep(1000);
    }
#endif

    return 0;
}


/**
 * @brief 示例代码, 依次读取 PD1~PD5 这 6 个 GPIO 口状态, 存入 Res 数组
 * @param Device 设备 Device class, 本例为: GPIO_Demo
 * @param Res GPIO 状态存储数组
 */
void Get_Buttons_State(const shared_ptr<Device_class>& Device, u8 *Res)
{
    if (Switch_Board_GPIO_Control == nullptr || Device == nullptr || Res == nullptr)
    {
        cout << "Fun Get_Buttons_State() param invalid.";
        return;
    }

    Switch_Board_GPIO_Control->m_GPIO.GPIOx_Read(Device, GPIOD, GPIO_PIN_6,  1000);
    usleep(2000);
    Res[1] = Switch_Board_GPIO_Control->m_GPIO.Get_GPIOx_Value(GPIOD, GPIO_PIN_6);

    Switch_Board_GPIO_Control->m_GPIO.GPIOx_Read(Device, GPIOD, GPIO_PIN_5,  1000);
    usleep(2000);
    Res[2] = Switch_Board_GPIO_Control->m_GPIO.Get_GPIOx_Value(GPIOD, GPIO_PIN_5);

    Switch_Board_GPIO_Control->m_GPIO.GPIOx_Read(Device, GPIOD, GPIO_PIN_4,  1000);
    usleep(2000);
    Res[3] = Switch_Board_GPIO_Control->m_GPIO.Get_GPIOx_Value(GPIOD, GPIO_PIN_4);

    Switch_Board_GPIO_Control->m_GPIO.GPIOx_Read(Device, GPIOD, GPIO_PIN_3,  1000);
    usleep(2000);
    Res[4] = Switch_Board_GPIO_Control->m_GPIO.Get_GPIOx_Value(GPIOD, GPIO_PIN_3);

    Switch_Board_GPIO_Control->m_GPIO.GPIOx_Read(Device, GPIOD, GPIO_PIN_2,  1000);
    usleep(2000);
    Res[5] = Switch_Board_GPIO_Control->m_GPIO.Get_GPIOx_Value(GPIOD, GPIO_PIN_2);

    Switch_Board_GPIO_Control->m_GPIO.GPIOx_Read(Device, GPIOD, GPIO_PIN_1,  1000);
    usleep(2000);
    Res[6] = Switch_Board_GPIO_Control->m_GPIO.Get_GPIOx_Value(GPIOD, GPIO_PIN_1);
}

