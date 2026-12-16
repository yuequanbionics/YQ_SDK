# 读取主控上一个 GPIO 脚的状态
GPIOx_Read("GPIOD","GPIO_PIN_6")

# Set 主控上一个 GPIO 脚的状态
GPIOx_Write("GPIOD","GPIO_PIN_6",1)
GPIOx_Write("GPIOD","GPIO_PIN_6",0)

# 将某个 GPIO 配置为输入模式, 主要用于读 GPIO 状态
Set_GPIOx_To_Input_Mode("GPIOD","GPIO_PIN_6")

# 将某个 GPIO 配置为推挽输出模式
Set_GPIOx_To_Output_PP_Mode("GPIOD","GPIO_PIN_6")

# 将某个 GPIO 配置为开漏输出模式
Set_GPIOx_To_Output_OD_Mode("GPIOD","GPIO_PIN_6")