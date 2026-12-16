import string
Serial_Config_Data ={
    "En": 1,
    "Instance": 2,
    "BaudRate": 3,
    "WordLength": 4,
    "Stm_Tx_Rx_GPIO": 5,
    "Stm_Pin": 6,
    "Other_Config": 7,
    "Serial_menu": 8,
    "Serial_ID": 9,
    "Serial_DMA_Stream": 10,
    "Serial_485_Port": 11,
    "Serial_485_Pin": 12
}
cfg = {
    "Serial_1_Config": {
        "Serial_CH": "USART1",
        "Serial_menu": 1,
        "Serial_EN": true,
        "Serial_Baud": 115200,
        "Serial_ID": 200,
        "WordLength": "UART_WORDLENGTH_8B",
        "Stm_Tx_Rx_GPIO": {
            "Tx_GPIO": "GPIOA",
            "Rx_GPIO": "GPIOA",
            "Tx_GPIO_PIN": "GPIO_PIN_9",
            "Rx_GPIO_PIN": "GPIO_PIN_10"
        },
        "Other_Config": {
            "GPIO_AF": "GPIO_AF7_USART1",
            "Serial_interrupt": "USART1_IRQn",
            "TX_DMA": "DMA_REQUEST_USART1_TX",
            "RX_DMA": "DMA_REQUEST_USART1_RX",
            "TX_DMA_STREAM": "DMA1_Stream3",
            "RX_DMA_STREAM": "DMA1_Stream2"
        },
        "485_Enable":false
    },
    "Serial_3_Config": {
        "Serial_CH": "USART3",
        "Serial_menu": 3,
        "Serial_EN": true,
        "Serial_Baud": 115200,
        "Serial_ID": 200,
        "WordLength": "UART_WORDLENGTH_8B",
        "Stm_Tx_Rx_GPIO": {
            "Tx_GPIO": "GPIOD",
            "Rx_GPIO": "GPIOD",
            "Tx_GPIO_PIN": "GPIO_PIN_8",
            "Rx_GPIO_PIN": "GPIO_PIN_9"
        },
        "Other_Config": {
            "GPIO_AF": "GPIO_AF7_USART3",
            "Serial_interrupt": "USART3_IRQn",
            "TX_DMA": "DMA_REQUEST_USART3_TX",
            "RX_DMA": "DMA_REQUEST_USART3_RX",
            "TX_DMA_STREAM": "DMA1_Stream1",
            "RX_DMA_STREAM": "DMA1_Stream0"
        },
        "485_Enable":false
    },
    "Serial_485_Config": {
        "Serial_CH": "UART5",
        "Serial_menu": 5,
        "Serial_EN": true,
        "Serial_Baud": 115200,
        "Serial_ID": 200,
        "WordLength": "UART_WORDLENGTH_8B",
        "Stm_Tx_Rx_GPIO": {
            "Tx_GPIO": "GPIOC",
            "Rx_GPIO": "GPIOD",
            "Tx_GPIO_PIN": "GPIO_PIN_12",
            "Rx_GPIO_PIN": "GPIO_PIN_2"
        },
        "Other_Config": {
            "GPIO_AF": "GPIO_AF8_UART5",
            "Serial_interrupt": "UART5_IRQn",
            "TX_DMA": "DMA_REQUEST_UART5_TX",
            "RX_DMA": "DMA_REQUEST_UART5_RX",
            "TX_DMA_STREAM": "DMA1_Stream1",
            "RX_DMA_STREAM": "DMA1_Stream0"
        },
        "485_Enable": {
            "GPIO_DE_Port": "GPIOC",
            "GPIO_DE_Pin": "GPIO_PIN_8"
        }
    },
    "Serial_485_8_Config": {
        "Serial_CH": "UART8",
        "Serial_menu": 8,
        "Serial_EN": true,
        "Serial_Baud": 115200,
        "Serial_ID": 200,
        "WordLength": "UART_WORDLENGTH_8B",
        "Stm_Tx_Rx_GPIO": {
            "Tx_GPIO": "GPIOE",
            "Rx_GPIO": "GPIOE",
            "Tx_GPIO_PIN": "GPIO_PIN_1",
            "Rx_GPIO_PIN": "GPIO_PIN_0"
        },
        "Other_Config": {
            "GPIO_AF": "GPIO_AF8_UART8",
            "Serial_interrupt": "UART8_IRQn",
            "TX_DMA": "DMA_REQUEST_UART8_TX",
            "RX_DMA": "DMA_REQUEST_UART8_RX",
            "TX_DMA_STREAM": "DMA1_Stream1",
            "RX_DMA_STREAM": "DMA1_Stream0"
        },
        "485_Enable": {
            "GPIO_DE_Port": "GPIOE",
            "GPIO_DE_Pin": "GPIO_PIN_2"
        }
    }
}

class serial_data_class
    static id = 0
    static len = 0
    static data = []
end

Head = 6

class Serial_Class
    static config = cfg
    def Serial_Init(CH)
        serial_config = self.config[CH]

        serial_param(Serial_Config_Data["Serial_menu"]          ,serial_config["Serial_menu"])
        serial_param(Serial_Config_Data["Instance"]             ,serial_config["Serial_CH"])
        serial_param(Serial_Config_Data["BaudRate"]             ,serial_config["Serial_Baud"])
        serial_param(Serial_Config_Data["WordLength"]           ,serial_config["WordLength"])
        serial_param(Serial_Config_Data["Stm_Tx_Rx_GPIO"]       ,serial_config["Stm_Tx_Rx_GPIO"]["Tx_GPIO"]
                                                                ,serial_config["Stm_Tx_Rx_GPIO"]["Rx_GPIO"])
        serial_param(Serial_Config_Data["Stm_Pin"]              ,serial_config["Stm_Tx_Rx_GPIO"]["Tx_GPIO_PIN"]
                                                                ,serial_config["Stm_Tx_Rx_GPIO"]["Rx_GPIO_PIN"])
        serial_param(Serial_Config_Data["Other_Config"]         ,serial_config["Other_Config"]["RX_DMA"]
                                                                ,serial_config["Other_Config"]["GPIO_AF"]
                                                                ,serial_config["Other_Config"]["Serial_interrupt"])
        serial_param(Serial_Config_Data["Serial_DMA_Stream"]    ,serial_config["Other_Config"]["TX_DMA_STREAM"]
                                                                ,serial_config["Other_Config"]["RX_DMA_STREAM"])
        if serial_config["485_Enable"] != false
            serial_param(Serial_Config_Data["Serial_485_Port"]  ,serial_config["485_Enable"]["GPIO_DE_Port"])
            serial_param(Serial_Config_Data["Serial_485_Pin"]   ,serial_config["485_Enable"]["GPIO_DE_Pin"])
        end

        serial_param(Serial_Config_Data["Serial_ID"]            ,serial_config["Serial_ID"])
        serial_param(Serial_Config_Data["En"]                   ,serial_config["Serial_EN"])

    end

    def ASCII_Serial_Send(ch,send_data)

        var str_len = size(send_data)

        serial_send(str_len)
        serial_send(ch)

        var i = 0
        while i < str_len
            serial_send(string.byte(send_data[i]))
            i += 1
        end

    end

    def HEX_Serial_Send(ch,send_data)

        var str_len = size(send_data)

        serial_send(str_len)
        serial_send(ch)

        var i = 0
        while i < str_len
            serial_send(send_data[i])
            i += 1
        end

    end

    def Serial_Receive(ch)
        serial_data_class.data.clear()
        var str_len = get_serial(ch,2) | get_serial(ch,3) << 8
        serial_data_class.len = str_len - Head
        var i = 6
        while i < str_len
            serial_data_class.data.push(get_serial(ch,i))
            i += 1
        end
        return serial_data_class
    end

end

return Serial_Class()

