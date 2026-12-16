import Can_Class as Can

# 配置通道
Can.config["Can_Instance"] = 2
# 配置波特率
# Can.config["Can_Baud"] = "FD_Can_2M_4M"
# CAN初始化
Can.Can_Init()

CH = 2
ID = 0x123
send_data = [0x74,0x65,0x73,0x74]
# CAN发送 1：通道 2：帧ID 3：发送数据
Can.Can_Send(CH, ID, send_data)

# 开启berry接收
berry_receive(1)
# 延迟2000ms
delay_ms(2000)
# 关闭berry接收
berry_receive(0)
# CAN接收
data = Can.Can_Receive()
print(data.data,data.id,data.len)
