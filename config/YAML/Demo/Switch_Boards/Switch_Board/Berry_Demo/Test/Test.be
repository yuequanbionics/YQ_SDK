import Can_Class as Can
import Serial_Class as Serial

# 配置通道
Can.config["Can_Instance"] = 2
# 配置波特率
# Can.config["Can_Baud"] = "FD_Can_2M_4M"
# CAN初始化
Can.Can_Init()
Serial.Serial_Init("Serial_1_Config")

berry_receive(1)
i = 0
while(1)
    can_data = Can.Can_Receive()
    # print("can_data")
    # print(can_data.len,can_data.data)
    if(can_data.len>0)
        print(can_data.len,can_data.data)
        Serial.HEX_Serial_Send(1,can_data.data)
    end

    ID = 0x123
    serial_data = Serial.Serial_Receive(1)
    # print("serial_data")
    # print(serial_data)
    if(serial_data.len>0)
        print(serial_data.len,serial_data.data)
        Can.Can_Send(2, ID, serial_data.data)
    end
    i+=1
    delay_ms(10)
end
