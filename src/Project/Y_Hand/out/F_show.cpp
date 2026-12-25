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
#include <cmath>
#include <unistd.h>
#include <filesystem>
#include <csignal>
#include <iomanip>

using namespace std;

Robot_Hardware *Test_Robot = nullptr;
shared_ptr<Device_class>  Motor1_Device;
Motor * Motor1_Control = nullptr;

// 信号退出标记
volatile sig_atomic_t g_need_exit = 0;

// ctrl+c 信号回调
void sigint_handler(int sig)
{
    (void)sig;
    g_need_exit = 1;
}

// PID全局变量
float Kp = 0.00100f;
float Ki = 0.000150f;
float Kd = 0.0f;

float PD_KD = 0.00f;

float integral = 0.0f;
float last_err = 0.0f;

/**
 * @brief 简单PID计算
 * @param target 目标
 * @param fb 反馈
 * @param dt 采样时间，单位秒
 * @return pid输出
 */
float pid_calc(float target, float fb, float dt)
{
    if(dt <= 1e-6f) return 0;

    float err = target - fb;

    integral += err * dt;
    float diff = (err - last_err) / dt;

    float out = Kp * err + Ki * integral + Kd * diff;

    last_err = err;
    return out;
}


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

    if(Test_Robot->Init_TOP(ADDR) != 0)
    { 
        cout << "Init_ERR" << endl;
        delete Test_Robot;
        return -1;
    }

    signal(SIGINT, sigint_handler);

    Motor1_Device = Test_Robot->Get_Device_For_Name("Motor_1");
    Motor1_Control = (Motor*)Test_Robot->Get_Control_Class( Motor1_Device);

    float P[30], V[30], F[30];     // 存储电机反馈数据：位置(Position)、速度(Velocity)、力(电流 0-100 参数为百分比*100) //从1开始
    float TEMP[2];
    s16 force_sensor_data;
    float F_Zero_offest = 0.0f;
    float F_S = 0.0f;

    Motor1_Control->Send_MIT_PD_Control_Data(Motor1_Device, 0, 0, 0, 0, 0);
    std::this_thread::sleep_for(std::chrono::milliseconds(500));

    int times = 100;
    while (times-- && !g_need_exit)
    {   
        Motor1_Control->Send_MIT_PD_Control_Data(Motor1_Device, 0, 0, 0, 0, 0);
        Test_Robot->Send_Buff_Data();
        usleep(1000 * 1000 / 100);
        Motor1_Control->Get_Motor_FB_Data( Motor1_Device,  &P[1],  &V[1], &F[1], TEMP, &force_sensor_data); //从1开始
        force_sensor_data = -force_sensor_data;
        F_Zero_offest += (float)force_sensor_data;
        
        std::ostringstream oss;
        oss << force_sensor_data;
        oss << "\r\n";
        std::string message = oss.str();
        UDP_Send_Data(&UDP_Def_one, (uint8_t*)message.c_str(), message.length());
    }
    F_Zero_offest /= 100.0f;

    float control = 0;
    while (true)
    {   
        // 检测Ctrl+c标记
        if(g_need_exit)
        {
            cout << "\n收到 Ctrl+C，电机归零，准备退出..." << endl;
            for(int cc = 0; cc < 100; cc++)
            {
                Motor1_Control->Send_MIT_PD_Control_Data(Motor1_Device, 0, 0, 0, 0, 0);
                Test_Robot->Send_Buff_Data();
                usleep(1000 * 1000 / 1000);
            }
            break;
        }

        if(control > 2.0f)
            control = 2.0f;
        if(control < -2.0f)
            control = -2.0f;

        Motor1_Control->Send_MIT_PD_Control_Data(Motor1_Device, 0, 0, control, 0, PD_KD);
        Test_Robot->Send_Buff_Data();
        usleep(1000 * 1000 / 1000);
        Motor1_Control->Get_Motor_FB_Data( Motor1_Device,  &P[1],  &V[1], &F[1], TEMP, &force_sensor_data); //从1开始
        force_sensor_data = -force_sensor_data;
        F_S = (float)force_sensor_data - F_Zero_offest;

        // 修复bug：1/1000 整数除法等于0，改成0.001f
        control = pid_calc(500, F_S, 0.001f);
        
        std::ostringstream oss;
        oss << F_S;
        oss << "\r\n";
        std::string message = oss.str();
        UDP_Send_Data(&UDP_Def_one, (uint8_t*)message.c_str(), message.length());
    }

    // 资源释放
    delete Test_Robot;
    cout << "程序安全退出完成" << endl;
    return 0;
}
