# Berry CAN / Serial / GPIO 示例说明

本文档说明当前目录中的 Berry 示例程序：

- [`CAN/Can_Class.be`](CAN/Can_Class.be)：CAN 配置与收发封装类
- [`CAN/Can_Test.be`](CAN/Can_Test.be)：CAN 初始化、发送和接收示例
- [`Serial/Serial_Class.be`](Serial/Serial_Class.be)：串口配置与收发封装类
- [`Serial/Serial_Test.be`](Serial/Serial_Test.be)：串口初始化、发送和接收示例
- [`GPIO/GPIO_Test.be`](GPIO/GPIO_Test.be)：GPIO 读取、写入及模式配置示例

Berry 示例应进入 Berry Shell 后执行。也可先通过 MCU Shell 上传文件，再执行脚本：

```text
send <本地路径>/Can_Test.be
berry
Can_Test.be
```

## 1. CAN 示例

### 1.1 文件说明

`Can_Class.be` 定义了 `Can_Class`，用于集中配置 CAN 实例、波特率和收发参数，并在最后返回一个类实例：

```berry
import Can_Class as Can
```

其中：

- `Can_Enable`：默认 CAN 实例、使能状态和波特率
- `Can_CMD_Data_Enum`：CAN 参数名称与参数宏编号的映射
- `cfg`：不同波特率对应的 CAN 注册配置
- `Can_Init()`：应用 CAN 配置
- `Can_Send()`：发送一帧数据
- `Can_Receive()`：读取一帧接收到的数据

### 1.2 CAN 配置

默认配置：

```berry
Can_Enable = {
    "Can_EN": true,
    "Can_Instance": 1,
    "Can_Baud": "Classic_Can_1M",
    "Can_Complete": true
}
```

常用配置项：

| 配置项 | 类型 | 说明 |
|---|---|---|
| `Can_EN` | 布尔值 | 是否使能 CAN |
| `Can_Instance` | 整数 | CAN 实例编号，示例中通常为 `1` 或 `2` |
| `Can_Baud` | 字符串 | 波特率配置名称 |
| `Can_Complete` | 布尔值 | 是否提交完整配置 |

脚本支持以下预置波特率配置：

| 配置名称 | 帧格式 | 仲裁域 / 数据域 |
|---|---|---|
| `Classic_Can_1M` | Classic CAN | 标准 1 Mbit/s |
| `FD_Can_2M_4M` | CAN FD + BRS | 2 Mbit/s / 4 Mbit/s |
| `FD_Can_2M_2M` | CAN FD + BRS | 2 Mbit/s / 2 Mbit/s |
| `FD_Can_1M_5M` | CAN FD + BRS | 1 Mbit/s / 5 Mbit/s |

修改实例或波特率：

```berry
import Can_Class as Can

Can.config["Can_Instance"] = 2
Can.config["Can_Baud"] = "FD_Can_2M_4M"
Can.Can_Init()
```

### 1.3 发送 CAN 数据

`Can_Test.be` 中的发送示例：

```berry
CH = 2
ID = 0x123
send_data = [0x74, 0x65, 0x73, 0x74]
Can.Can_Send(CH, ID, send_data)
```

参数说明：

| 参数 | 说明 |
|---|---|
| `CH` | CAN 通道 |
| `ID` | CAN 标准帧或扩展帧 ID |
| `send_data` | 要发送的字节数组 |

发送时 `Can_Send(ch, id, send_data)` 会依次调用：

```berry
can_send(str_len)
can_send(ch)
can_send(id)
can_send(每个数据字节)
```

发送示例中的字节数组为 `0x74, 0x65, 0x73, 0x74`，对应 ASCII 文本 `test`。

### 1.4 接收 CAN 数据

接收前先切换 MCU 数据到 Berry 接收模式：

```berry
berry_receive(1)
delay_ms(2000)
berry_receive(0)

data = Can.Can_Receive()
print(data)
```

参数说明：

- `berry_receive(1)`：开启 Berry 接收模式
- `berry_receive(0)`：恢复主控与 SDK 正常通信
- `delay_ms(2000)`：等待 2000 ms，期间收集 MCU 接收到的数据
- `Can.Can_Receive()`：从接收缓冲区读取数据

将消息的每个字节放入 Berry 数组并返回

### 1.5 CAN 完整示例

```berry
import Can_Class as Can

Can.config["Can_Instance"] = 2
Can.Can_Init()

CH = 2
ID = 0x123
send_data = [0x74, 0x65, 0x73, 0x74]
Can.Can_Send(CH, ID, send_data)

berry_receive(1)
delay_ms(2000)
berry_receive(0)

data = Can.Can_Receive()
print(data)
```

> 示例中的 `CH = 2` 和 `Can_Instance = 2` 应根据硬件实际 CAN 通道修改。

---

## 2. Serial 示例

### 2.1 文件说明

`Serial_Class.be` 定义了串口配置和收发封装类，并在最后返回一个实例：

```berry
import Serial_Class as Serial
```

预置配置：

| 配置名称 | 实例 | 波特率 | 默认用途 |
|---|---|---:|---|
| `Serial_1_Config` | USART1 | 115200 | TX PA9，RX PA10 |
| `Serial_3_Config` | USART3 | 115200 | TX PD8，RX PD9 |
| `Serial_485_Config` | UART5 | 115200 | TX PC12，RX PD2，带 485 收发使能 |

可修改串口波特率：

```berry
Serial.config["Serial_1_Config"]["Serial_Baud"] = 9600
Serial.Serial_Init("Serial_1_Config")
```

也可修改配置中的引脚、DMA、中断或串口编号。修改后重新调用 `Serial_Init()`。

### 2.2 初始化串口

通过配置名称初始化对应串口：

```berry
Serial.Serial_Init("Serial_1_Config")
```

初始化函数会依次设置：

- 串口通道和使能状态
- 波特率
- 数据位长度
- TX/RX GPIO 和引脚
- GPIO AF、中断和 DMA 请求
- TX/RX DMA 数据流
- 485 方向控制端口和引脚（若启用）
- 串口业务 ID

### 2.3 发送 ASCII 字符串

```berry
CH = 1
Serial.ASCII_Serial_Send(CH, "test")
```

`ASCII_Serial_Send()` 使用 `string.byte(send_data[i])` 将字符串逐字符转换为字节，适合发送 ASCII 文本。

调用前需导入字符串模块：

```berry
import string
import Serial_Class as Serial
```

### 2.4 发送十六进制字节

`Serial_Test.be` 使用字节数组发送：

```berry
CH = 1
send_data = [0x74, 0x65, 0x73, 0x74]
Serial.HEX_Serial_Send(CH, send_data)
```

发送时封装函数会依次调用：

```berry
serial_send(str_len)
serial_send(ch)
serial_send(每个数据字节)
```

发送示例中的字节数组对应字符串 `test`。

### 2.5 接收串口数据

```berry
berry_receive(1)
delay_ms(2000)
berry_receive(0)

data = Serial.Serial_Receive(CH)
print(data)
```

接收函数会：

将消息的每个字节放入 Berry 数组并返回

示例输出形式：

```berry
[116, 101, 115, 116]
```

对应 ASCII 字符串 `test`。

### 2.6 Serial 完整示例

```berry
import Serial_Class as Serial

Serial.Serial_Init("Serial_1_Config")

CH = 1
send_data = [0x74, 0x65, 0x73, 0x74]
Serial.HEX_Serial_Send(CH, send_data)

berry_receive(1)
delay_ms(2000)
berry_receive(0)

data = Serial.Serial_Receive(CH)
print(data)
```

---

## 3. GPIO 示例

`GPIO_Test.be`演示主控 GPIO 的读取、写入和模式切换。

### 3.1 读取引脚

```berry
GPIOx_Read("GPIOD", "GPIO_PIN_6")
```

参数：

| 参数 | 示例 | 说明 |
|---|---|---|
| GPIO 端口 | `GPIOD` | GPIO 端口名称 |
| GPIO 引脚 | `GPIO_PIN_6` | 引脚名称 |

调用前应先将引脚配置为输入模式。

### 3.2 写入引脚

```berry
GPIOx_Write("GPIOD", "GPIO_PIN_6", 1)
GPIOx_Write("GPIOD", "GPIO_PIN_6", 0)
```

第三个参数：

- `1`：输出高电平
- `0`：输出低电平

调用前应先将引脚配置为相应的输出模式。

### 3.3 配置输入模式

```berry
Set_GPIOx_To_Input_Mode("GPIOD", "GPIO_PIN_6")
```

用于读取 GPIO 状态。

### 3.4 配置推挽输出模式

```berry
Set_GPIOx_To_Output_PP_Mode("GPIOD", "GPIO_PIN_6")
```

用于普通数字输出。

### 3.5 配置开漏输出模式

```berry
Set_GPIOx_To_Output_OD_Mode("GPIOD", "GPIO_PIN_6")
```

适合需要外部上拉或开漏连接的应用场景。

### 3.6 GPIO 完整示例

```berry
Set_GPIOx_To_Output_PP_Mode("GPIOD", "GPIO_PIN_6")
GPIOx_Write("GPIOD", "GPIO_PIN_6", 1)
delay_ms(500)
GPIOx_Write("GPIOD", "GPIO_PIN_6", 0)

Set_GPIOx_To_Input_Mode("GPIOD", "GPIO_PIN_6")
GPIOx_Read("GPIOD", "GPIO_PIN_6")
```

> 修改 GPIO 端口或引脚前，应确认 MCU 硬件资源可用，并避免与串口、CAN、调试接口或板载外设冲突。

---

## 4. Berry 通用函数

示例中使用的主要函数：

| 函数 | 参数 | 功能 |
|---|---|---|
| `delay_ms` | `毫秒数` | 延迟指定时间 |
| `berry_receive` | `0` 或 `1` | `1`：接收数据切换到 Berry；`0`：恢复 MCU 与 SDK 通信 |
| `can_param` | 参数类型、参数值 | 配置 CAN 参数 |
| `can_send` | 一字节数据 | 发送 CAN 数据 |
| `get_can` | 缓冲区偏移量 | 按顺序获取一组数据 读完一组后读下一组|
| `serial_param` | 参数类型和一个或多个参数值 | 配置串口参数 |
| `serial_send` | 一字节数据 | 发送串口数据 |
| `get_serial` | 通道和缓冲区偏移量 | 获取指定位置的串口接收数据 |
| `GPIOx_Read` | GPIO 端口、引脚 | 读取 GPIO 状态 |
| `GPIOx_Write` | GPIO 端口、引脚、电平值 | 设置 GPIO 输出状态 |
| `Set_GPIOx_To_Input_Mode` | GPIO 端口、引脚 | 配置为输入模式 |
| `Set_GPIOx_To_Output_PP_Mode` | GPIO 端口、引脚 | 配置为推挽输出模式 |
| `Set_GPIOx_To_Output_OD_Mode` | GPIO 端口、引脚 | 配置为开漏输出模式 |

Berry 类示例中还使用了 Berry 内置语法：

- `import ... as ...`：导入并命名模块
- `class` / `def`：定义类和方法
- `static config =`：定义可从外部修改的静态配置
- `for cfg_key : can_cfg.keys()`：遍历字典键
- `if ... end`：条件判断
- `while ... end`：循环
- `return`：返回数组、类实例或其他值

---

## 5. 使用流程

### 5.1 上传脚本

在 MCU Shell 中上传脚本：

```text
send CAN/Can_Class.be
send CAN/Can_Test.be
send Serial/Serial_Class.be
send Serial/Serial_Test.be
send GPIO/GPIO_Test.be
```

如果脚本需要放在不同目录，可同时指定 MCU 目标文件名：

```text
send CAN/Can_Class.be system/Can_Class.be
```

### 5.2 执行脚本

进入 Berry Shell：

```text
berry
```

然后在 Berry 提示符中执行脚本内容或导入类：

```text
import Can_Class as Can
Can.config["Can_Instance"] = 2
Can.Can_Init()
```

完成后输入：

```text
exit
```

退出 Berry Shell，返回 MCU Shell。

---

## 6. 注意事项

1. CAN 和串口波特率必须与外部设备匹配。
2. CAN 实例、通道和串口通道不是同一个编号概念，应按硬件接线核对。
3. CAN 和串口接收前应调用 `berry_receive(1)`，接收完成后应调用 `berry_receive(0)`，避免阻断 SDK 正常通信。
4. 接收等待时间可通过 `delay_ms()` 调整；总线数据量较大时应适当增加等待时间。
5. GPIO 操作前应确认引脚名称、端口和上下拉配置，并检查硬件是否允许该引脚配置为指定模式。
6. 修改配置后需要重新调用 `Can_Init()` 或 `Serial_Init()` 才会应用配置。
7. `485_Enable` 为 `false` 时不配置 485 方向控制端口；配置为对象时才设置对应的 DE GPIO。
