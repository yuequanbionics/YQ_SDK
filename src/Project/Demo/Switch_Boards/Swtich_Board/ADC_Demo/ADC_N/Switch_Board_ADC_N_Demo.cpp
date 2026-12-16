#include "syst.hpp"
#include "UDP.hpp"
#include "HARDWARE_TOP.hpp"
#include "Switch_Board.hpp"
#include "ADC.hpp"

#include <iostream>
#include <filesystem>
#include "unistd.h"

using namespace std;


/* 板上 ADC 实例与输入引脚映射 (见 Devices.yaml 中的 ADC_N 配置):
 *   ADC1: Rank1 = CH1 -> PF11 (ADC1_INP2), Rank2 = CH2 -> PB1 (ADC1_INP5)
 *   ADC2: Rank1 = CH1 -> PF13 (ADC2_INP2)
 *   ADC3: Rank1 = CH1 -> PC3_C (ADC3_INP1)
 */
#define ADC_INSTANCE_1          1
#define ADC_INSTANCE_2          2
#define ADC_INSTANCE_3          3
#define ADC_READ_TIMEOUT_MS     1000


static Robot_Hardware *Test_Robot;

/**
 * @brief Switch_Board 设备实例与控制句柄
 */
static shared_ptr<Device_class> Switch_Board_ADC;
static Main_B *Switch_Board_ADC_Control;

/* 保存三个 ADC 实例的采集结果: R_ADC[0]->ADC1, R_ADC[1]->ADC2, R_ADC[2]->ADC3 */
static ADC_Result R_ADC[ADCW_INSTANCE_COUNT];


/* Local function declaration */
static int Get_All_ADC_State(const shared_ptr<Device_class>& Device, ADC_Result *Res);


int main(int argc, char* argv[])
{
    (void)argc;
    (void)argv;

    /* 1. ------------- 初始化硬件对象 ------------- */
    Test_Robot = new Robot_Hardware();
    Test_Robot->Add_Device_Type(Switch_Board_Type, Switch_Board_Device_Init, Switch_Board_Device_CallBack_F, Switch_Board_Device_Delete_F);

    const filesystem::path exe_path = filesystem::canonical("/proc/self/exe");
    const filesystem::path dir_path = exe_path.parent_path();
    cout << "程序所在目录: " << dir_path << endl;

    const string ADDR = dir_path.string() + "/../config/YAML/Demo/Switch_Boards/Switch_Board/ADC_Demo/ADC_N/TOP.yaml";

    const string Config = "None";
    // const string Config = R"(
    // PC_IP: 192.168.3.244
    // SN: asdf1234567
    // Boards:
    //   - Id: 101
    //     IP: 192.168.3.101
    //     Port: 15000
    // )";


    /* 2. ------------- 初始化 TOP 配置 ------------- */
    /* Init_TOP 会按 Devices.yaml 中的 ADC_N 列表依次配置 ADC1 / ADC2 / ADC3 */
    if (Test_Robot->Init_TOP(ADDR, Config) != 0)
    {
        cout << "Init_ERR" << endl;
        return -1;
    }


    /* 3. ------------- 获取 Switch_Board 设备实例 ------------- */
    Switch_Board_ADC = Test_Robot->Get_Device_For_Name("ADC_Demo");
    Switch_Board_ADC_Control = static_cast<Main_B*>(Test_Robot->Get_Control_Class(Switch_Board_ADC));



    /* ------------- 代码动态配置与回调示例 ------------- */
#if 0
    // 方式一: 在运行时通过 Configure() 重配单个实例参数 (不支持局部更新, 须填写完整配置)
    // 注意: ADC1 与 ADC2 共用时钟分频和 IRQ 优先级, 修改分频时应同步重配两者
    ADC_InitConfig adc1_cfg{};
    adc1_cfg.Instance           = ADC_INSTANCE_1;
    adc1_cfg.Enable             = 1;
    adc1_cfg.IrqEnable          = 1;
    adc1_cfg.IrqPreemptPriority = 5;
    adc1_cfg.IrqSubPriority     = 0;
    adc1_cfg.ClockPrescaler     = ADC_CLOCK_ASYNC_DIV2;
    adc1_cfg.Resolution         = ADC_RESOLUTION_12B;       // 示例: 改为 12 位分辨率
    adc1_cfg.LeftBitShift       = ADC_LEFTBITSHIFT_NONE;
    adc1_cfg.OversamplingMode   = DISABLE;
    adc1_cfg.OversamplingRatio  = 1;

    adc1_cfg.RankCount               = 2;
    adc1_cfg.Ranks[0].Rank           = ADC_REGULAR_RANK_1;
    adc1_cfg.Ranks[0].Channel        = ADC_CHANNEL_2;       // PF11
    adc1_cfg.Ranks[0].SamplingTime   = ADC_SAMPLETIME_64CYCLES_5;
    adc1_cfg.Ranks[1].Rank           = ADC_REGULAR_RANK_2;
    adc1_cfg.Ranks[1].Channel        = ADC_CHANNEL_5;       // PB1
    adc1_cfg.Ranks[1].SamplingTime   = ADC_SAMPLETIME_64CYCLES_5;

    adc1_cfg.GpioCount           = 2;
    adc1_cfg.Gpios[0].Port       = GPIOF;
    adc1_cfg.Gpios[0].Init.Pin   = GPIO_PIN_11;
    adc1_cfg.Gpios[1].Port       = GPIOB;
    adc1_cfg.Gpios[1].Init.Pin   = GPIO_PIN_1;

    Switch_Board_ADC_Control->ADCs.Configure(Switch_Board_ADC, adc1_cfg, ADC_READ_TIMEOUT_MS);


    // 方式二: 单通道多 Rank 批量采样 (将 ADC1 CH1=PF11 重复配置到 Rank 1~16)
    // 一次 ADCx_Read() 会连续转换 16 次并按 Rank 顺序存入 result.samples[0..15]
    ADC_InitConfig batch_cfg{};
    batch_cfg.Instance          = ADC_INSTANCE_1;
    batch_cfg.Enable            = 1;
    batch_cfg.IrqEnable         = 1;
    batch_cfg.ClockPrescaler    = ADC_CLOCK_ASYNC_DIV2;
    batch_cfg.Resolution        = ADC_RESOLUTION_16B;
    batch_cfg.RankCount         = ADCW_RANK_MAX;            // 1~16
    for (unsigned i = 0; i < batch_cfg.RankCount; ++i)
    {
        batch_cfg.Ranks[i].Rank         = ADC_RankValue(i);
        batch_cfg.Ranks[i].Channel      = ADC_CHANNEL_2;    // PF11
        batch_cfg.Ranks[i].SamplingTime = ADC_SAMPLETIME_16CYCLES_5;
    }
    batch_cfg.GpioCount          = 1;                       // 同一物理引脚只配置一次 GPIO
    batch_cfg.Gpios[0].Port      = GPIOF;
    batch_cfg.Gpios[0].Init.Pin  = GPIO_PIN_11;
    Switch_Board_ADC_Control->ADCs.Configure(Switch_Board_ADC, batch_cfg, ADC_READ_TIMEOUT_MS);

    // 方式三: 注册数据回调 (仅在采样成功且回包匹配时于接收线程触发; 回调内不要阻塞或再发 ADC 请求)
    Switch_Board_ADC_Control->ADCs.SetDataCallback([](const ADC_Result& res) {
        cout << "[Callback] ADC" << static_cast<int>(res.instance)
             << " sample_count=" << static_cast<int>(res.sample_count) << endl;
    });
#endif

    /* 4. ------------- 周期读取全部 3 个实例共 4 路输入 ------------- */
    while (true)
    {

#if 0
        // 多 Rank 批量采样时的结果遍历示例 (配合上方方式二使用)
        ADC_Result batch_res{};
        if (Switch_Board_ADC_Control->ADCs.ADCx_Read(Switch_Board_ADC, ADC_INSTANCE_1, batch_res, ADC_READ_TIMEOUT_MS) == 0)
        {
            cout << "ADC1 Batch (" << static_cast<int>(batch_res.sample_count) << " samples): ";
            for (unsigned i = 0; i < batch_res.sample_count; ++i)
            {
                if (i > 0) cout << ", ";
                cout << batch_res.samples[i];
            }
            cout << endl;
        }
#endif

        /* 默认示例: 依次读取 ADC1(2路) / ADC2(1路) / ADC3(1路) 并打印原始计数 */
        if (Get_All_ADC_State(Switch_Board_ADC, R_ADC) == 0)
        {
            if (R_ADC[0].sample_count >= 2)
            {
                cout << "ADC1 CH1 (PF11) : " << R_ADC[0].samples[0] << endl;
                cout << "ADC1 CH2 (PB1)  : " << R_ADC[0].samples[1] << endl;
            }
            if (R_ADC[1].sample_count >= 1)
            {
                cout << "ADC2 CH1 (PF13) : " << R_ADC[1].samples[0] << endl;
            }
            if (R_ADC[2].sample_count >= 1)
            {
                cout << "ADC3 CH1 (PC3_C): " << R_ADC[2].samples[0] << endl;
            }
            cout << "--------" << endl;
        }

        usleep(100000);
    }

    return 0;
}


/**
 * @brief 依次触发 ADC1 / ADC2 / ADC3 采样一次, 按实例顺序存入 Res[0..2]
 * @param Device 设备 Device_class, 本例对应 Devices.yaml 中的 ADC_Demo
 * @param Res 采样结果数组, 长度须至少为 ADCW_INSTANCE_COUNT (3)
 * @return 0 表示全部成功, 负数为首个失败实例的状态码 (-ADCW_Status)
 */
static int Get_All_ADC_State(const shared_ptr<Device_class>& Device, ADC_Result *Res)
{
    if (Switch_Board_ADC_Control == nullptr || Device == nullptr || Res == nullptr)
    {
        cout << "Fun Get_All_ADC_State() param invalid." << endl;
        return -ADCW_INVALID;
    }

    const uint8_t instances[ADCW_INSTANCE_COUNT] = {ADC_INSTANCE_1, ADC_INSTANCE_2, ADC_INSTANCE_3};
    for (unsigned i = 0; i < ADCW_INSTANCE_COUNT; ++i)
    {
        int status = Switch_Board_ADC_Control->ADCs.ADCx_Read(Device, instances[i], Res[i], ADC_READ_TIMEOUT_MS);
        if (status != 0)
        {
            cout << "ADC" << static_cast<int>(instances[i]) << " Read ERR, status = " << status << endl;
            return status;
        }
    }

    return 0;
}
