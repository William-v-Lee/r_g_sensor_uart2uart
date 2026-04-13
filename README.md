# R_G_UART2UART 使用说明

本文档面向最终联调用户，说明当前固件如何工作、如何接线、如何测试。

## 1. 功能概述

本工程实现三串口桥接：

- `UART0`：上联口（连接上位机）
- `UART1`：下联口 1
- `UART2`：下联口 2（可选）

支持两种常用联调方式：

- 双口快速联调：仅 `UART0 <-> UART1`
- 三口协议联调：`UART0` 下发路由到 `UART1/2`，`UART1/2` 上报到 `UART0`

## 2. 协议说明（当前程序）

### 2.1 帧格式

`AA 55 | ver | src | dst | len | payload | crc16(lo,hi)`

- `AA 55`：帧头
- `ver`：协议版本，固定 `0x01`
- `src`：源端口
- `dst`：目标端口
- `len`：负载长度（字节）
- `payload`：业务数据
- `crc16`：Modbus CRC16（多项式 `0xA001`，低字节在前）

### 2.2 端口编号

- `0x00`：UART0
- `0x01`：UART1
- `0x02`：UART2
- `0xFF`：广播（发给 UART1 和 UART2）

### 2.3 路由规则

- 上位机从 `UART0` 下发帧，设备按 `dst` 转发到目标下联口。
- 下联口 `UART1/2` 收到数据后，设备封装上报帧发送到 `UART0`，上位机通过 `src` 判断来源口。

## 3. 使用前准备

1. 已烧录当前工程固件到板卡。  
2. 确认串口参数一致（默认文档示例使用 `115200 8N1`）。  
3. 连接串口：
   - PC 串口 A <-> MCU `UART0`
   - PC 串口 B <-> MCU `UART1`
   - （可选）PC 串口 C <-> MCU `UART2`
4. 安装 Python 依赖：

```bash
pip install pyserial
```

## 4. 测试脚本用法

脚本：`test/test_uart.py`

### 4.1 双口模式（仅 UART0 与 UART1，推荐先跑）

```bash
python test/test_uart.py --uart0 COM10 --uart1 COM33 --baud 115200 --u0u1-only
```

该模式会执行：

- `UART0 -> UART1`：发送一段测试字节，检查 UART1 是否收到一致数据
- `UART1 -> UART0`：发送一段测试字节，检查 UART0 是否收到一致数据

输出 `RESULT: PASS` 即通过。

### 4.2 三口协议模式（UART0/1/2）

```bash
python test/test_uart.py --uart0 COM10 --uart1 COM33 --uart2 COM34 --baud 115200 --count 20
```

默认执行两项：

- `USART0 route by dst`：验证下发路由和广播
- `USART1/2 -> USART0 framed uplink`：验证上行封包及来源标识

可按需跳过：

```bash
python test/test_uart.py --uart0 COM10 --uart1 COM33 --uart2 COM34 --skip-u0-route
python test/test_uart.py --uart0 COM10 --uart1 COM33 --uart2 COM34 --skip-uplink
```

## 5. 上位机发送示例

目标：从上位机发给 `UART1`，payload 为 `11 22 33 44`

1. `src=00`（UART0）  
2. `dst=01`（UART1）  
3. `len=04`  
4. `body = 01 00 01 04 11 22 33 44`  
5. 对 body 计算 CRC16（低字节在前）  
6. 最终发送：`AA 55 + body + crc_lo + crc_hi`

注意：旧格式 `AA 55 ... 0A 0D` 不再适用当前程序。

## 6. 常见问题排查

### 6.1 只接了 UART0、UART1，为什么失败？

请使用 `--u0u1-only`。默认模式会校验 UART2，未连接时会失败。

### 6.2 收到的数据像“协议帧头”而不是原始 payload？

这是协议模式的正常行为。上行数据会被设备封装成协议帧后再发给上位机。

### 6.3 完全收不到数据

请依次检查：

1. 串口号是否正确（设备管理器中的 COM 号）。
2. 波特率/校验位/停止位是否一致。
3. TX/RX/GND 是否正确连接。
4. 是否打开了错误的测试模式（双口场景应使用 `--u0u1-only`）。
