#include "syst.hpp"
#include "UDP.hpp"
#include "HARDWARE_TOP.hpp"
#include "Custom_TOP.hpp"
#include "Motor_TOP.hpp"
#include "Switch_Board.hpp"
#include "Auto_Set_Id.hpp"
#include "Led_Device.hpp"

#include <iostream>
#include <chrono>
#include <iomanip>
#include <ctime>
#include <math.h>
#include "unistd.h"
#include <filesystem>
#include <iomanip> 

using namespace std;

Robot_Hardware *Test_Robot;
shared_ptr<Device_class>  Motor1_Device;
Motor * Motor1_Control;



int main(int argc, char* argv[])
{
    UDP_Def UDP_Def_one;
    Init_One_UDP_Connect(&UDP_Def_one, inet_addr("127.0.0.1"), htons(16201));

    Test_Robot = new Robot_Hardware();
    Test_Robot->Add_Device_Type(Switch_Board_Type, Switch_Board_Device_Init, Switch_Board_Device_CallBack_F, Switch_Board_Device_Delete_F);
    Test_Robot->Add_Device_Type(Led_Device_TYPE, Led_Device_Init, Led_Device_CallBack_F, Led_Device_Delete_F);
    Test_Robot->Add_Device_Type(Motor_Device_Type, Motor_Device_Init, Motor_Device_CallBack_F, Motor_Device_Delete_F);
    Test_Robot->Add_Device_Type(Auto_Set_Id_Type, Auto_Set_Id_Init, Auto_Set_Id_CallBack_F, Auto_Set_Id_Delete_F);
 
    filesystem::path exe_path = filesystem::canonical("/proc/self/exe");  
    filesystem::path dir_path = exe_path.parent_path();
    std::cout << "程序所在目录: " << dir_path << std::endl;
    string ADDR = dir_path.string() + "/../config/YAML/Y_Hand/li_wen_zhi/TOP.yaml";
    string Config = "None";

    if(Test_Robot->Init_TOP(ADDR) != 0)
    { 
        cout << "Init_ERR" << endl;
        return -1;
    }

    Motor1_Device = Test_Robot->Get_Device_For_Name("Motor_1");
    Motor1_Control = (Motor*)Test_Robot->Get_Control_Class( Motor1_Device);


    float S = 0;                   // 正弦函数相位变量（随时间递增）
    float P[30], V[30], F[30];     // 存储电机反馈数据：位置(Position)、速度(Velocity)、力(电流 0-100 参数为百分比*100) //从1开始
    float TEMP[2];
    s16 force_sensor_data;
    s32 adc_val;

    float Kp = 0;
    float Kd = 0;

    float PP_old = 0;
    constexpr int time_step = 1000 * 1000 / 250;
    while (true)
    {   
        S += 0.0125f;                                                          // 位置步长, 角度
        float PP = sin(S) * 360.0f;                                            // MIT 目标控制位置
        float VV = (PP - PP_old) * (static_cast<float>(1000000) / time_step);  // MIT 控制目标速度, 它是位置的微分
        float TT = -sin(S)*0.5f;   

    
        Motor1_Control->Send_MIT_PD_Control_Data( Motor1_Device, PP, 0, 0, Kp, Kd);

        // 发送控制缓冲区数据到硬件
        Test_Robot->Send_Buff_Data();

        // 控制周期延时
        usleep(time_step);


        Motor1_Control->Get_Motor_FB_Data( Motor1_Device,  &P[1],  &V[1], &F[1], TEMP, &force_sensor_data); //从1开始

        std::ostringstream oss;



        oss << force_sensor_data;
        oss << "\r\n";
        std::string message = oss.str();
        UDP_Send_Data(&UDP_Def_one, (uint8_t*)message.c_str(), message.length());


    }
    return 0;
}
