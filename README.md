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

## 5. 用户最关心：到底该发什么、会收到什么

本节是按当前固件行为给出的“可直接照抄”案例。

### 5.1 上位机从 UART0 下发到 UART1/UART2

规则：

- 上位机必须发**完整协议帧**到 `UART0`。
- MCU 校验 `crc16` 通过后，只把 `payload` 转发到目标下联口。
- `UART1/UART2` 收到的是**纯 payload**，不带协议头。

#### 案例 A：UART0 下发到 UART1

- 上位机发送到 `UART0`：
  - `AA 55 01 00 01 04 11 22 33 44 C0 23`
- 字段含义：
  - `ver=01 src=00 dst=01 len=04 payload=11 22 33 44 crc=C0 23`
- 预期接收：
  - `UART1` 收到：`11 22 33 44`
  - `UART2` 收不到此包

#### 案例 B：UART0 下发到 UART2

- 上位机发送到 `UART0`：
  - `AA 55 01 00 02 03 55 66 77 09 D2`
- 预期接收：
  - `UART2` 收到：`55 66 77`
  - `UART1` 收不到此包

#### 案例 C：UART0 广播到 UART1+UART2

- 上位机发送到 `UART0`：
  - `AA 55 01 00 FF 02 A5 5A 6B 75`
- 预期接收：
  - `UART1` 收到：`A5 5A`
  - `UART2` 收到：`A5 5A`

### 5.2 下联口 UART1/UART2 上报到 UART0

规则：

- 下联口发送原始字节给 MCU。
- MCU 会把每个字节封成一帧后从 `UART0` 上报给上位机（`len=1`）。
- 上位机通过 `src` 判断来源口：
  - `src=01` 来自 UART1
  - `src=02` 来自 UART2

#### 案例 D：UART1 发 `31`，UART0 会收到什么

- `UART1` 发送：`31`
- `UART0` 接收（上位机看到）：
  - `AA 55 01 01 00 01 31 D8 78`

#### 案例 E：UART2 发 `A0`，UART0 会收到什么

- `UART2` 发送：`A0`
- `UART0` 接收（上位机看到）：
  - `AA 55 01 02 00 01 A0 19 90`

> 注意：旧格式 `AA 55 ... 0A 0D` 不再适用当前程序。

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

