#include "syst.hpp"
#include "UDP.hpp"
#include "HARDWARE_TOP.hpp"
#include "Switch_Board.hpp"
#include "ADC.hpp"

#include <iostream>
#include <filesystem>
#include "unistd.h"

using namespace std;


/* ADC_S 模式固定使用 ADC1 / ADC_CHANNEL_2 / PF11 (Rank 1) */
#define ADC_SIMPLE_INSTANCE     1
#define ADC_READ_TIMEOUT_MS     1000


static Robot_Hardware *Test_Robot;

/**
 * @brief Switch_Board 设备实例与控制句柄
 */
static shared_ptr<Device_class> Switch_Board_ADC;
static Main_B *Switch_Board_ADC_Control;

/* 用于保存单次 ADC 采集结果 */
static ADC_Result R_ADC;


/* Local function declaration */
static int Get_ADC_Value(const shared_ptr<Device_class>& Device, uint8_t Instance, ADC_Result *Res);


int main(int argc, char* argv[])
{

    /* 1. ------------- 初始化硬件对象 ------------- */
    Test_Robot = new Robot_Hardware();
    Test_Robot->Add_Device_Type(Switch_Board_Type, Switch_Board_Device_Init, Switch_Board_Device_CallBack_F, Switch_Board_Device_Delete_F);

    const filesystem::path exe_path = filesystem::canonical("/proc/self/exe");
    const filesystem::path dir_path = exe_path.parent_path();
    cout << "程序所在目录: " << dir_path << endl;

    const string ADDR = dir_path.string() + "/../config/YAML/Demo/Switch_Boards/Switch_Board/ADC_Demo/ADC_S/TOP.yaml";


    const string Config = "None";
    // const string Config = R"(
    // PC_IP: 192.168.3.245
    // SN: asdf1234567
    // Boards:
    //   - Id: 101

    //     IP: 192.168.3.243
    //     # Port: 19001
    // )";

    /* 2. ------------- 初始化 TOP 配置 ------------- */
    /* Init_TOP 会解析 Devices.yaml 中的 ADC_S 节点, 自动完成 ADC1 (PF11) 初始化 */
    if (Test_Robot->Init_TOP(ADDR, Config) != 0)
    {
        cout << "Init_ERR" << endl;
        return -1;
    }


    /* 3. ------------- 获取 Switch_Board 设备实例 ------------- */
    Switch_Board_ADC = Test_Robot->Get_Device_For_Name("ADC_Demo");
    Switch_Board_ADC_Control = static_cast<Main_B*>(Test_Robot->Get_Control_Class(Switch_Board_ADC));


    /* 4. ------------- 周期读取 ADC1 CH1 (PF11) 原始计数 ------------- */
    while (true)
    {
        int status = Get_ADC_Value(Switch_Board_ADC, ADC_SIMPLE_INSTANCE, &R_ADC);
        if (status == 0 && R_ADC.sample_count > 0)
        {
            cout << "ADC1 CH1 (PF11): " << R_ADC.samples[0] << endl;
        }
        else
        {
            cout << "ADC1 Read ERR, status = " << status << endl;
        }
        cout << "--------" << endl;

        usleep(100000);
    }

    return 0;
}


/**
 * @brief 触发指定 ADC 实例采样一次, 并将回包结果存入 Res
 * @param Device 设备 Device_class, 本例对应 Devices.yaml 中的 ADC_Demo
 * @param Instance ADC 实例编号 (1~3)
 * @param Res 采样结果结构体指针
 * @return 0 表示成功, 负数为 SDK/MCU 状态码 (-ADCW_Status)
 */
static int Get_ADC_Value(const shared_ptr<Device_class>& Device, uint8_t Instance, ADC_Result *Res)
{
    if (Switch_Board_ADC_Control == nullptr || Device == nullptr || Res == nullptr)
    {
        cout << "Fun Get_ADC_Value() param invalid." << endl;
        return -ADCW_INVALID;
    }

    return Switch_Board_ADC_Control->ADCs.ADCx_Read(Device, Instance, *Res, ADC_READ_TIMEOUT_MS);
}
