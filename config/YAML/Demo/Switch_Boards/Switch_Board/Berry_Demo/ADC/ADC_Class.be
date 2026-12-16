import string

ADCW_CONFIG_BASE = 1
ADCW_CONFIG_RANK = 3

cfg = {
    "CAN_N1" : {
        "ADC_Instance": 1,   
        "ADC_EN": true,
        "ADC_IrqEnable": true,
        "ADC_IrqPreemptPriority": 5,
        "ADC_IrqSubPriority": 0,
        "ADC_Init": {
            "ADC_ClockPrescaler": "ADC_CLOCK_ASYNC_DIV2",
            "ADC_Resolution": "ADC_RESOLUTION_16B",
            "ADC_LeftBitShift": "ADC_LEFTBITSHIFT_NONE",
            "ADC_OversamplingMode": "DISABLE",
            "ADC_Oversampling_Ratio": 1
        },
        "ADC_Rank" : {
            "ADC_Rank0": {
                "ADC_Rank": "ADC_REGULAR_RANK_1",
                "ADC_Channel": "ADC_CHANNEL_2",
                "ADC_SamplingTime": "ADC_SAMPLETIME_16CYCLES_5",
                "ADC_OffsetNumber": "ADC_OFFSET_NONE",
                "ADC_Offset": 0
            },
            "ADC_Rank1": {
                "ADC_Rank": "ADC_REGULAR_RANK_2",
                "ADC_Channel": "ADC_CHANNEL_5",
                "ADC_SamplingTime": "ADC_SAMPLETIME_64CYCLES_5",
                "ADC_OffsetNumber": "ADC_OFFSET_NONE",
                "ADC_Offset": 0
            },
        },
        "ADC_GPIOConfig" : {
            "ADC_GPIOConfig0": {
                "GPIO_Port": "GPIOF",
                "GPIO_Pin": "GPIO_PIN_11"
            },
            "ADC_GPIOConfig1": {
                "GPIO_Port": "GPIOB",
                "GPIO_Pin": "GPIO_PIN_1"
            }
        }
    }
}

class ADC_Class
    static ADC_N = cfg

    def ADC_Init()
        for ADC_config : cfg
            for GPIO_config : ADC_config["ADC_GPIOConfig"]
                Set_GPIOx_To_Analog_Mode(GPIO_config["GPIO_Port"], GPIO_config["GPIO_Pin"])
            end
            Init_config = ADC_config["ADC_Init"]
            adc_base_param(ADCW_CONFIG_BASE,ADC_config["ADC_Instance"], ADC_config["ADC_EN"],ADC_config["ADC_Rank"].size(),  ADC_config["ADC_IrqPreemptPriority"], ADC_config["ADC_IrqSubPriority"],ADC_config["ADC_IrqEnable"],Init_config["ADC_ClockPrescaler"], Init_config["ADC_Resolution"], Init_config["ADC_LeftBitShift"], Init_config["ADC_OversamplingMode"], Init_config["ADC_Oversampling_Ratio"])


            i=0;
            for Channel_config : ADC_config["ADC_Rank"]
                adc_rank_param(ADCW_CONFIG_RANK,ADC_config["ADC_Instance"],i,ADC_config["ADC_Rank"].size(), Channel_config["ADC_Channel"], Channel_config["ADC_SamplingTime"], Channel_config["ADC_OffsetNumber"], Channel_config["ADC_Offset"])
                i+=1
            end
        end
    end
end
return ADC_Class()
