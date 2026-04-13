#!/usr/bin/env python3
"""
UART2UART test tool for protocol:
AA 55 | ver | src | dst | len | payload | crc16(lo,hi)
"""

import argparse
import sys
import time
from typing import Dict, List, Optional, Tuple

import serial

FRAME_HEAD = bytes([0xAA, 0x55])
PROTOCOL_VER = 0x01
PORT_UART0 = 0x00
PORT_UART1 = 0x01
PORT_UART2 = 0x02
PORT_BROADCAST = 0xFF


def crc16_modbus(data: bytes) -> int:
    crc = 0xFFFF
    for value in data:
        crc ^= value
        for _ in range(8):
            if crc & 0x0001:
                crc = (crc >> 1) ^ 0xA001
            else:
                crc >>= 1
    return crc & 0xFFFF


def build_frame(src: int, dst: int, payload: bytes) -> bytes:
    body = bytes([PROTOCOL_VER, src & 0xFF, dst & 0xFF, len(payload) & 0xFF]) + payload
    crc = crc16_modbus(body)
    return FRAME_HEAD + body + bytes([crc & 0xFF, (crc >> 8) & 0xFF])


def parse_frames(buffer: bytearray) -> List[Tuple[int, int, int, bytes]]:
    """Parse complete frames from buffer and remove consumed bytes."""
    frames: List[Tuple[int, int, int, bytes]] = []
    while True:
        start = buffer.find(FRAME_HEAD)
        if start < 0:
            buffer.clear()
            break
        if start > 0:
            del buffer[:start]

        if len(buffer) < 8:
            break

        ver = buffer[2]
        src = buffer[3]
        dst = buffer[4]
        payload_len = buffer[5]
        total_len = 2 + 4 + payload_len + 2
        if len(buffer) < total_len:
            break

        payload = bytes(buffer[6:6 + payload_len])
        recv_crc = buffer[6 + payload_len] | (buffer[7 + payload_len] << 8)
        body = bytes(buffer[2:6 + payload_len])
        calc_crc = crc16_modbus(body)

        if (ver == PROTOCOL_VER) and (recv_crc == calc_crc):
            frames.append((src, dst, payload_len, payload))
            del buffer[:total_len]
        else:
            del buffer[0]
    return frames


def collect_frames(ser: serial.Serial, timeout_s: float) -> List[Tuple[int, int, int, bytes]]:
    deadline = time.time() + timeout_s
    buf = bytearray()
    frames: List[Tuple[int, int, int, bytes]] = []
    while time.time() < deadline:
        waiting = ser.in_waiting
        if waiting > 0:
            buf.extend(ser.read(waiting))
            frames.extend(parse_frames(buf))
        else:
            time.sleep(0.002)
    return frames


def read_raw_bytes(ser: serial.Serial, expect_len: int, timeout_s: float) -> bytes:
    deadline = time.time() + timeout_s
    buf = bytearray()
    while (time.time() < deadline) and (len(buf) < expect_len):
        waiting = ser.in_waiting
        if waiting > 0:
            buf.extend(ser.read(waiting))
        else:
            time.sleep(0.002)
    return bytes(buf)


def test_u0_u1_passthrough(ser0: serial.Serial, ser1: serial.Serial) -> bool:
    print("[TEST] UART0 <-> UART1 passthrough only")
    tx_u0 = build_frame(PORT_UART0, PORT_UART1, bytes([0x11, 0x22, 0x33, 0x44]))
    tx_u1 = bytes([0x31, 0x32, 0x33, 0x34, 0x35])

    ser0.reset_input_buffer()
    ser1.reset_input_buffer()
    ser0.write(tx_u0)
    time.sleep(0.05)
    rx_u1 = read_raw_bytes(ser1, len(tx_u0), 0.6)

    ser0.reset_input_buffer()
    ser1.reset_input_buffer()
    ser1.write(tx_u1)
    time.sleep(0.05)
    rx_u0 = read_raw_bytes(ser0, len(tx_u1), 0.6)

    ok0 = rx_u1 == tx_u0
    ok1 = rx_u0 == tx_u1
    ok = ok0 and ok1
    if not ok0:
        print(f"  U0->U1 mismatch: expect={tx_u0.hex(' ')} got={rx_u1.hex(' ')}")
    if not ok1:
        print(f"  U1->U0 mismatch: expect={tx_u1.hex(' ')} got={rx_u0.hex(' ')}")
    print("  RESULT:", "PASS" if ok else "FAIL")
    return ok


def test_u0_to_downlink(ser0: serial.Serial, ser1: serial.Serial, ser2: Optional[serial.Serial]) -> bool:
    print("[TEST] USART0 route by dst")
    p1 = bytes([0x11, 0x22, 0x33, 0x44])
    p2 = bytes([0x55, 0x66, 0x77])
    pb = bytes([0xA5, 0x5A])

    ser0.reset_input_buffer()
    ser1.reset_input_buffer()
    if ser2 is not None:
        ser2.reset_input_buffer()

    ser0.write(build_frame(PORT_UART0, PORT_UART1, p1))
    time.sleep(0.05)
    rx1_1 = read_raw_bytes(ser1, len(p1), 0.4)
    rx2_1 = read_raw_bytes(ser2, 1, 0.1) if ser2 is not None else b""

    ok = rx1_1 == p1 and (ser2 is None or len(rx2_1) == 0)
    if not ok:
        print(f"  step1 fail: uart1={rx1_1.hex(' ')} uart2={rx2_1.hex(' ')}")

    if ser2 is not None:
        ser1.reset_input_buffer()
        ser2.reset_input_buffer()
        ser0.write(build_frame(PORT_UART0, PORT_UART2, p2))
        time.sleep(0.05)
        rx1_2 = read_raw_bytes(ser1, 1, 0.1)
        rx2_2 = read_raw_bytes(ser2, len(p2), 0.4)
        ok = ok and (len(rx1_2) == 0) and (rx2_2 == p2)
        if not ((len(rx1_2) == 0) and (rx2_2 == p2)):
            print(f"  step2 fail: uart1={rx1_2.hex(' ')} uart2={rx2_2.hex(' ')}")

    ser1.reset_input_buffer()
    if ser2 is not None:
        ser2.reset_input_buffer()
    ser0.write(build_frame(PORT_UART0, PORT_BROADCAST, pb))
    time.sleep(0.05)
    rx1_b = read_raw_bytes(ser1, len(pb), 0.3)
    rx2_b = read_raw_bytes(ser2, len(pb), 0.3) if ser2 is not None else pb
    ok = ok and (rx1_b == pb) and (rx2_b == pb)
    if not ((rx1_b == pb) and (rx2_b == pb)):
        print(f"  step3 fail: uart1={rx1_b.hex(' ')} uart2={rx2_b.hex(' ')}")

    print("  RESULT:", "PASS" if ok else "FAIL")
    return ok


def test_downlink_to_u0_frames(
    ser0: serial.Serial,
    ser1: serial.Serial,
    ser2: Optional[serial.Serial],
    count: int,
) -> bool:
    print(f"[TEST] USART1/2 -> USART0 framed uplink, count={count}")
    tx1 = bytes([i & 0xFF for i in range(count)])
    tx2 = bytes([((0x80 + i) & 0xFF) for i in range(count)]) if ser2 is not None else b""

    ser0.reset_input_buffer()
    ser1.reset_input_buffer()
    if ser2 is not None:
        ser2.reset_input_buffer()

    ser1.write(tx1)
    if ser2 is not None:
        ser2.write(tx2)

    frames = collect_frames(ser0, timeout_s=2.0)

    got: Dict[int, List[int]] = {
        PORT_UART1: [],
        PORT_UART2: [],
    }
    invalid = 0
    for src, dst, payload_len, payload in frames:
        if dst != PORT_UART0 or payload_len != 1 or len(payload) != 1:
            invalid += 1
            continue
        if src in got:
            got[src].append(payload[0])
        else:
            invalid += 1

    ok1 = bytes(got[PORT_UART1]) == tx1
    ok2 = (bytes(got[PORT_UART2]) == tx2) if ser2 is not None else True
    ok = ok1 and ok2 and (invalid == 0)

    print(
        "  frames=%d, uart1_rx=%d, uart2_rx=%d, invalid=%d"
        % (len(frames), len(got[PORT_UART1]), len(got[PORT_UART2]), invalid)
    )
    if not ok1:
        print(f"  UART1 mismatch: expect={tx1.hex(' ')} got={bytes(got[PORT_UART1]).hex(' ')}")
    if not ok2:
        print(f"  UART2 mismatch: expect={tx2.hex(' ')} got={bytes(got[PORT_UART2]).hex(' ')}")
    print("  RESULT:", "PASS" if ok else "FAIL")
    return ok


def open_port(name: str, baud: int, timeout: float) -> serial.Serial:
    return serial.Serial(port=name, baudrate=baud, timeout=timeout)


def main() -> int:
    parser = argparse.ArgumentParser(description="GD32 UART bridge protocol tester (src/dst/len/crc16)")
    parser.add_argument("--uart0", required=True, help="PC serial mapped to MCU USART0")
    parser.add_argument("--uart1", required=True, help="PC serial mapped to MCU USART1")
    parser.add_argument("--uart2", help="PC serial mapped to MCU USART2")
    parser.add_argument("--baud", type=int, default=115200, help="Baudrate (default: 115200)")
    parser.add_argument("--count", type=int, default=20, help="Uplink bytes per downlink port (default: 20)")
    parser.add_argument("--u0u1-only", action="store_true", help="Only test UART0 and UART1 passthrough")
    parser.add_argument("--skip-u0-route", action="store_true", help="Skip USART0 route-by-dst test")
    parser.add_argument("--skip-uplink", action="store_true", help="Skip USART1/2 uplink framing test")
    args = parser.parse_args()

    ports: List[Optional[serial.Serial]] = [None, None, None]
    try:
        ports[0] = open_port(args.uart0, args.baud, 0.05)
        ports[1] = open_port(args.uart1, args.baud, 0.05)
        if args.uart2:
            ports[2] = open_port(args.uart2, args.baud, 0.05)
        ser0 = ports[0]
        ser1 = ports[1]
        ser2 = ports[2]
        assert ser0 is not None and ser1 is not None

        ok = True
        if args.u0u1_only:
            ok = test_u0_u1_passthrough(ser0, ser1) and ok
        else:
            if not args.skip_u0_route:
                ok = test_u0_to_downlink(ser0, ser1, ser2) and ok
            if not args.skip_uplink:
                ok = test_downlink_to_u0_frames(ser0, ser1, ser2, args.count) and ok

        return 0 if ok else 2
    except serial.SerialException as exc:
        print(f"[ERROR] Serial open/read/write failed: {exc}")
        return 1
    finally:
        for s in ports:
            if s is not None and s.is_open:
                s.close()


if __name__ == "__main__":
    sys.exit(main())
