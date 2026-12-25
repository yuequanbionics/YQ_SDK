#include <math.h>
#include <unistd.h>

#include <chrono>
#include <ctime>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <thread>

#include "Auto_Set_Id.hpp"
#include "Custom_TOP.hpp"
#include "HARDWARE_TOP.hpp"
#include "Motor_TOP.hpp"
#include "Phu_Motor_TOP.hpp"
#include "Switch_Board.hpp"
#include "syst.hpp"

using namespace std;

float pos, vel, cur;

Robot_Hardware* Test_Robot;

shared_ptr<Device_class> Main_Switch_Board;
shared_ptr<Device_class> rhu14_motor_7;
shared_ptr<Device_class> rhu14_motor_8;
shared_ptr<Device_class> rhu14_motor_9;

shared_ptr<Device_class> Motor_Dev_1;
shared_ptr<Device_class> Motor_Dev_2;
shared_ptr<Device_class> Motor_Dev_3;
shared_ptr<Device_class> Motor_Dev_4;
shared_ptr<Device_class> Motor_Dev_5;

Main_B* Main_Switch_Board_Control;
Phu_Motor* rhu14_motor_7_ctl;
Phu_Motor* rhu14_motor_8_ctl;
Phu_Motor* rhu14_motor_9_ctl;

Motor* Motor_Ctl_1;
Motor* Motor_Ctl_2;
Motor* Motor_Ctl_3;
Motor* Motor_Ctl_4;
Motor* Motor_Ctl_5;

double target = 12;
double step = 0.0005;

float P4, V4, T4;

float position = 0.0f;

#ifndef HAVE_ROS
int main(int argc, char* argv[])
#else
int hardware_init(const string& ADDR, const string& Config)
#endif
{
    Test_Robot = new Robot_Hardware();
    Test_Robot->Add_Device_Type(Switch_Board_Type, Switch_Board_Device_Init, Switch_Board_Device_CallBack_F, Switch_Board_Device_Delete_F);
    Test_Robot->Add_Device_Type(Motor_Device_Type, Motor_Device_Init, Motor_Device_CallBack_F, Motor_Device_Delete_F);
    Test_Robot->Add_Device_Type(Auto_Set_Id_Type, Auto_Set_Id_Init, Auto_Set_Id_CallBack_F, Auto_Set_Id_Delete_F);
    Test_Robot->Add_Device_Type(Phu_Custom_Type, Phu_Custom_Motor_Device_Init, Phu_Custom_Motor_Device_CallBack_F, Phu_Custom_Motor_Device_Delete_F);

#ifndef HAVE_ROS
    filesystem::path exe_path = filesystem::canonical("/proc/self/exe");
    filesystem::path dir_path = exe_path.parent_path();
    std::cout << "程序所在目录: " << dir_path << std::endl;
    string ADDR = dir_path.string() + "/../config/YAML/Y_Bot/out/TOP.yaml";

    string Config = "None";
    //     string Config = R"(
    // PC_IP: 192.168.3.245
    // SN: asdf1234567
    // Boards:
    //   - Id: 101

    //     IP: 192.168.3.243
    //     # Port: 19001
    // )";
#endif
    if (Test_Robot->Init_TOP(ADDR, Config) != 0) {
        cout << "Init_ERR" << endl;
        return -1;
    }

    Main_Switch_Board = Test_Robot->Get_Device_For_Name("Main_Switch_Board");
    rhu14_motor_7 = Test_Robot->Get_Device_For_Name("RHU14_Motor_7");
    rhu14_motor_8 = Test_Robot->Get_Device_For_Name("RHU14_Motor_8");
    rhu14_motor_9 = Test_Robot->Get_Device_For_Name("RHU14_Motor_9");

    Motor_Dev_1 = Test_Robot->Get_Device_For_Name("Motor_1");
    Motor_Dev_2 = Test_Robot->Get_Device_For_Name("Motor_2");
    Motor_Dev_3 = Test_Robot->Get_Device_For_Name("Motor_3");
    Motor_Dev_4 = Test_Robot->Get_Device_For_Name("Motor_4");
    Motor_Dev_5 = Test_Robot->Get_Device_For_Name("Motor_5");

    Main_Switch_Board_Control = static_cast<Main_B*>(Test_Robot->Get_Control_Class(Main_Switch_Board));
    rhu14_motor_7_ctl = static_cast<Phu_Motor*>(Test_Robot->Get_Control_Class(rhu14_motor_7));
    rhu14_motor_8_ctl = static_cast<Phu_Motor*>(Test_Robot->Get_Control_Class(rhu14_motor_8));
    rhu14_motor_9_ctl = static_cast<Phu_Motor*>(Test_Robot->Get_Control_Class(rhu14_motor_9));

    Motor_Ctl_1 = static_cast<Motor*>(Test_Robot->Get_Control_Class(Motor_Dev_1));
    Motor_Ctl_2 = static_cast<Motor*>(Test_Robot->Get_Control_Class(Motor_Dev_2));
    Motor_Ctl_3 = static_cast<Motor*>(Test_Robot->Get_Control_Class(Motor_Dev_3));
    Motor_Ctl_4 = static_cast<Motor*>(Test_Robot->Get_Control_Class(Motor_Dev_4));
    Motor_Ctl_5 = static_cast<Motor*>(Test_Robot->Get_Control_Class(Motor_Dev_5));

    cout << "Init_OK ************************" << endl;

    for (auto Device = Test_Robot->Get_Device_Map()->begin();
         Device != Test_Robot->Get_Device_Map()->end(); ++Device) {
        cout << "Device_Name: " << Device->first
             << " ID: " << Device->second->Device_Main_Data.Main_Can_ID << endl;
    }

    cout << " *************** " << endl;
#ifndef HAVE_ROS

#ifndef motor_en
    float S = 0;
    float PP_old = 0;
    float P_FB, V_FB, F_FB;
    u16 error;
    float temp[2];

    /* 时间步长: 1000Hz */
    constexpr int time_step = 1000 * 1000 / 1000;

    while (1) {
        S += 0.0125f;                                                                // 位置步长, 角度
        const float PP = sin(S) * 20.0f;                                             // MIT 目标控制位置
        const float VV = (PP - PP_old) * (static_cast<float>(1000000) / time_step);  // MIT 控制目标速度, 位置的微分
        float TT = -sin(S) * 0.5f;                                                   // 电流前馈 A

        PP_old = PP;

        // Motor_Device 类型电机: 逐台显式控制, 便于单独调整或屏蔽某一台电机
        Motor_Ctl_1->Send_MIT_PD_Control_Data(Motor_Dev_1, PP, VV, 0, 500, 10);
        Motor_Ctl_2->Send_MIT_PD_Control_Data(Motor_Dev_2, PP, VV, 0, 500, 10);
        Motor_Ctl_3->Send_MIT_PD_Control_Data(Motor_Dev_3, PP, VV, 0, 500, 10);
        Motor_Ctl_4->Send_MIT_PD_Control_Data(Motor_Dev_4, PP, VV, 0, 500, 10);
        Motor_Ctl_5->Send_MIT_PD_Control_Data(Motor_Dev_5, PP, VV, 0, 500, 10);

        Motor_Ctl_1->Get_Motor_FB_Data(Motor_Dev_1, &P_FB, &V_FB, &F_FB, temp, &error);
        Motor_Ctl_2->Get_Motor_FB_Data(Motor_Dev_2, &P_FB, &V_FB, &F_FB, temp, &error);
        Motor_Ctl_3->Get_Motor_FB_Data(Motor_Dev_3, &P_FB, &V_FB, &F_FB, temp, &error);
        Motor_Ctl_4->Get_Motor_FB_Data(Motor_Dev_4, &P_FB, &V_FB, &F_FB, temp, &error);
        Motor_Ctl_5->Get_Motor_FB_Data(Motor_Dev_5, &P_FB, &V_FB, &F_FB, temp, &error);

        cout << "Motor_1:" << PP << temp[1] << endl;
        cout << "Motor_2:" << PP << temp[2] << endl;
        cout << "Motor_3:" << PP << temp[3] << endl;
        cout << "Motor_4:" << PP << temp[4] << endl;
        cout << "Motor_5:" << PP << temp[5] << endl;

        Test_Robot->Send_Buff_Data();
        usleep(time_step);
    }
#else

    while (1) {
        for (double t = 0; t <= 1.0; t += step) {
            rhu14_motor_7_ctl->Get_Motor_FB_Data(rhu14_motor_7, &P4, &V4, &T4);

            double k = 0.5 - 0.5 * cos(3.1415926 * t);

            position = P4 + (target - P4) * k;
            printf("%f, %f\r\n", P4, V4);
            rhu14_motor_7_ctl->Send_MIT_PD_Control_Data(rhu14_motor_7, position, 0.0, 0.0, 0.0, 0.0);

            usleep(10000);
        }
    }
#endif
#endif

    return 0;
}
