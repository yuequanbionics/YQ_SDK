import string
Can_Enable = {
    "Can_EN": true,
    "Can_Instance": 1,
    "Can_Baud": "Classic_Can_1M",
    "Can_Complete": true
}

Can_CMD_Data_Enum = {
    "Can_Instance": 0,
    "Can_EN": 1,
    "Can_FrameFormat": 2,
    "Can_Mode": 3,
    "Can_AutoRetransmission": 4,
    "Can_TransmitPause": 5,
    "Can_ProtocolException": 6,
    "Can_Nominal_Prescaler": 7,
    "Can_Nominal_SyncJumpWidth": 8,
    "Can_Nominal_TimeSeg1": 9,
    "Can_Nominal_TimeSeg2": 10,
    "Can_Data_Prescaler": 11,
    "Can_Data_SyncJumpWidth": 12,
    "Can_Data_TimeSeg1": 13,
    "Can_Data_TimeSeg2": 14,
    "Can_MessageRAMOffset": 15,
    "Can_StdFiltersNbr": 16,
    "Can_ExtFiltersNbr": 17,
    "Can_RxFifo0ElmtsNbr": 18,
    "Can_RxFifo0ElmtSize": 19,
    "Can_RxFifo1ElmtsNbr": 20,
    "Can_RxFifo1ElmtSize": 21,
    "Can_RxBuffersNbr": 22,
    "Can_RxBufferSize": 23,
    "Can_TxEventsNbr": 24,
    "Can_TxBuffersNbr": 25,
    "Can_TxFifoQueueElmtsNbr": 26,
    "Can_TxFifoQueueMode": 27,
    "Can_TxElmtSize": 28,
    "Can_Complete": 29
}
cfg = {
    "Classic_Can_1M": {
        "Can_FrameFormat": "FDCAN_FRAME_CLASSIC",
        "Can_Mode": "FDCAN_MODE_NORMAL",
        "Can_AutoRetransmission": true,
        "Can_TransmitPause": false,
        "Can_ProtocolException": false,
        "Can_Nominal_Prescaler": 2,
        "Can_Nominal_SyncJumpWidth": 9,
        "Can_Nominal_TimeSeg1": 30,
        "Can_Nominal_TimeSeg2": 9,
        "Can_Data_Prescaler": 1,
        "Can_Data_SyncJumpWidth": 4,
        "Can_Data_TimeSeg1": 15,
        "Can_Data_TimeSeg2": 4,
        "Can_StdFiltersNbr": 4,
        "Can_ExtFiltersNbr": 4,
        "Can_RxFifo0ElmtsNbr": 32,
        "Can_RxFifo0ElmtSize": "FDCAN_DATA_BYTES_64",
        "Can_RxFifo1ElmtsNbr": 0,
        "Can_RxFifo1ElmtSize": "FDCAN_DATA_BYTES_64",
        "Can_RxBuffersNbr": 0,
        "Can_RxBufferSize": "FDCAN_DATA_BYTES_64",
        "Can_TxEventsNbr": 0,
        "Can_TxBuffersNbr": 0,
        "Can_TxFifoQueueElmtsNbr": 16,
        "Can_TxFifoQueueMode": "FDCAN_TX_FIFO_OPERATION",
        "Can_TxElmtSize": "FDCAN_DATA_BYTES_64"
    },
    "FD_Can_2M_4M": {
        "Can_FrameFormat": "FDCAN_FRAME_FD_BRS",
        "Can_Mode": "FDCAN_MODE_NORMAL",
        "Can_AutoRetransmission": true,
        "Can_TransmitPause": false,
        "Can_ProtocolException": false,
        "Can_Nominal_Prescaler": 1,
        "Can_Nominal_SyncJumpWidth": 9,
        "Can_Nominal_TimeSeg1": 30,
        "Can_Nominal_TimeSeg2": 9,
        "Can_Data_Prescaler": 1,
        "Can_Data_SyncJumpWidth": 4,
        "Can_Data_TimeSeg1": 15,
        "Can_Data_TimeSeg2": 4,
        "Can_StdFiltersNbr": 4,
        "Can_ExtFiltersNbr": 4,
        "Can_RxFifo0ElmtsNbr": 32,
        "Can_RxFifo0ElmtSize": "FDCAN_DATA_BYTES_64",
        "Can_RxFifo1ElmtsNbr": 0,
        "Can_RxFifo1ElmtSize": "FDCAN_DATA_BYTES_64",
        "Can_RxBuffersNbr": 0,
        "Can_RxBufferSize": "FDCAN_DATA_BYTES_64",
        "Can_TxEventsNbr": 0,
        "Can_TxBuffersNbr": 0,
        "Can_TxFifoQueueElmtsNbr": 16,
        "Can_TxFifoQueueMode": "FDCAN_TX_FIFO_OPERATION",
        "Can_TxElmtSize": "FDCAN_DATA_BYTES_64"
    },
    "FD_Can_2M_2M": {
        "Can_FrameFormat": "FDCAN_FRAME_FD_BRS",
        "Can_Mode": "FDCAN_MODE_NORMAL",
        "Can_AutoRetransmission": true,
        "Can_TransmitPause": false,
        "Can_ProtocolException": false,
        "Can_Nominal_Prescaler": 1,
        "Can_Nominal_SyncJumpWidth": 9,
        "Can_Nominal_TimeSeg1": 30,
        "Can_Nominal_TimeSeg2": 9,
        "Can_Data_Prescaler": 1,
        "Can_Data_SyncJumpWidth": 9,
        "Can_Data_TimeSeg1": 30,
        "Can_Data_TimeSeg2": 9,
        "Can_StdFiltersNbr": 4,
        "Can_ExtFiltersNbr": 4,
        "Can_RxFifo0ElmtsNbr": 32,
        "Can_RxFifo0ElmtSize": "FDCAN_DATA_BYTES_64",
        "Can_RxFifo1ElmtsNbr": 0,
        "Can_RxFifo1ElmtSize": "FDCAN_DATA_BYTES_64",
        "Can_RxBuffersNbr": 0,
        "Can_RxBufferSize": "FDCAN_DATA_BYTES_64",
        "Can_TxEventsNbr": 0,
        "Can_TxBuffersNbr": 0,
        "Can_TxFifoQueueElmtsNbr": 16,
        "Can_TxFifoQueueMode": "FDCAN_TX_FIFO_OPERATION",
        "Can_TxElmtSize": "FDCAN_DATA_BYTES_64"
    },
    "FD_Can_1M_5M": {
        "Can_FrameFormat": "FDCAN_FRAME_FD_BRS",
        "Can_Mode": "FDCAN_MODE_NORMAL",
        "Can_AutoRetransmission": true,
        "Can_TransmitPause": false,
        "Can_ProtocolException": false,
        "Can_Nominal_Prescaler": 1,
        "Can_Nominal_SyncJumpWidth": 16,
        "Can_Nominal_TimeSeg1": 63,
        "Can_Nominal_TimeSeg2": 16,
        "Can_Data_Prescaler": 1,
        "Can_Data_SyncJumpWidth": 7,
        "Can_Data_TimeSeg1": 8,
        "Can_Data_TimeSeg2": 7,
        "Can_StdFiltersNbr": 4,
        "Can_ExtFiltersNbr": 4,
        "Can_RxFifo0ElmtsNbr": 32,
        "Can_RxFifo0ElmtSize": "FDCAN_DATA_BYTES_64",
        "Can_RxFifo1ElmtsNbr": 0,
        "Can_RxFifo1ElmtSize": "FDCAN_DATA_BYTES_64",
        "Can_RxBuffersNbr": 0,
        "Can_RxBufferSize": "FDCAN_DATA_BYTES_64",
        "Can_TxEventsNbr": 0,
        "Can_TxBuffersNbr": 0,
        "Can_TxFifoQueueElmtsNbr": 16,
        "Can_TxFifoQueueMode": "FDCAN_TX_FIFO_OPERATION",
        "Can_TxElmtSize": "FDCAN_DATA_BYTES_64"
    }
}

class can_data_class
    static id = 0
    static len = 0
    static data = []
end

Head = 6

def send_can_config(can_cfg, enum_table)
    for cfg_key : can_cfg.keys()
        if enum_table.contains(cfg_key)
            can_param(enum_table[cfg_key], can_cfg[cfg_key])
        end
    end
end

class Can_Class
    static config = Can_Enable
    def Can_Init()
        Can_config = cfg[Can_Enable["Can_Baud"]]

        if Can_Enable["Can_EN"] == true
            can_param(Can_CMD_Data_Enum["Can_Instance"],Can_Enable["Can_Instance"])
            if Can_Enable["Can_Instance"] == 1
                can_param(Can_CMD_Data_Enum["Can_MessageRAMOffset"],0)
            end
            if Can_Enable["Can_Instance"] == 2
                can_param(Can_CMD_Data_Enum["Can_MessageRAMOffset"],1280)
            end
            can_param(Can_CMD_Data_Enum["Can_EN"],Can_Enable["Can_EN"])
            send_can_config(Can_config, Can_CMD_Data_Enum)
            can_param(Can_CMD_Data_Enum["Can_Complete"],Can_Enable["Can_Complete"])
        end   

    end

    def Can_Send(ch,id,send_data)

        var str_len = size(send_data)

        can_send(str_len)
        can_send(ch)
        can_send(id)


        var i = 0
        while i < str_len
            can_send(send_data[i])
            i += 1
        end

    end

    def Can_Receive()
        can_data_class.data.clear()
        var i = 0
        var buf = []
        while i < 6
            buf.push(get_can(i))
            i += 1
        end
        can_data_class.id = buf[0] | buf[1] << 8
        var str_len = buf[2] | buf[3] << 8
        can_data_class.len = str_len - Head
        while i < str_len
            can_data_class.data.push(get_can(i))
            i += 1
        end
        return can_data_class
    end
end
return Can_Class()