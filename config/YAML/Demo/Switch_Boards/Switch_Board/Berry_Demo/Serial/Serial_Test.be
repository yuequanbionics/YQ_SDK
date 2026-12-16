import Serial_Class as Serial

# 配置波特率
# Serial.config["Serial_1_Config"]["Serial_Baud"] = 9600
# 串口初始化 串口通道
Serial.Serial_Init("Serial_1_Config")

CH =1
# var send_str = "test"
# ASCII_Serial_Send(CH,send_str)
send_data = [0x74,0x65,0x73,0x74]
# 串口发送 1：通道 2：发送数据
Serial.HEX_Serial_Send(CH,send_data)

# 开启berry接收
berry_receive(1)
# 延迟2000ms
delay_ms(2000)
# 关闭berry接收
berry_receive(0)
# 串口接收 通道
data = Serial.Serial_Receive(CH)
print(data.data,data.len)

