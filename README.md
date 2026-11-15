<h1 align="center">CAN Messenger with FreeRTOS Queues</h1>

<p align="center">
  <b>Sending and receiving BNO sensor packets over CAN1 and CAN2 on an STM32F446RE</b>
</p>

<p align="center">
  <img alt="C" src="https://img.shields.io/badge/C-STM32%20HAL-A8B9CC?logo=c&logoColor=white">
  <img alt="STM32F446RE" src="https://img.shields.io/badge/MCU-STM32F446RE-03234B?logo=stmicroelectronics&logoColor=white">
  <img alt="FreeRTOS" src="https://img.shields.io/badge/RTOS-FreeRTOS-5FA04E">
  <img alt="STM32CubeIDE" src="https://img.shields.io/badge/IDE-STM32CubeIDE-03234B">
</p>

**Demo video:** [Video/out.mp4](Video/out.mp4)

## Overview

A test project for the STM32F446RE board: the board sends CAN messages and receives them again. Two
generator tasks produce packets with BNO orientation data (quaternion w, x, y, z), a transmit task sends
them on CAN1, and the receive interrupt sorts the incoming packets into one queue per sensor.

## Task structure

```mermaid
flowchart LR
    g1[bno1_generator_task] --> q[tx_main_queue]
    g2[bno2_generator_task] --> q
    q --> tx[can1_tx_task] --> can[(CAN bus)]
    can --> isr[RxFifo0 callback]
    isr --> q1[queue 1] --> r1[can_rx_task1]
    isr --> q2[queue 2] --> r2[can_rx_task2]
    r1 & r2 --> log[uart_transmit_task<br/>USART2 log]
```

All log output goes through its own task, `uart_transmit_task`, so the other tasks never block on the UART.

## Running it

1. Open the project in STM32CubeIDE (`freertos_can_queues.ioc`), build, and flash the board.
2. Open a serial terminal at 115200 baud:
   ```bash
   screen /dev/ttyACM0 115200
   ```
3. Press the blue user button to start the transmission.

The terminal shows the button press, every sent message, and every received one:

```text
can1_tx_task to can1: ID=1, Data=1
RxFifo0MsgPendingCallback: ID=1, Data=1 pushed to queue 1
can_rx_task1: received w=1.000000 x=2.000000 y=3.000000 z=4.000000
bno2_generator_task to tx_main_queue: TargetID=2, DataID=2
RxFifo0MsgPendingCallback: ID=2, Data=2 pushed to queue 2
can1_tx_task to can1: ID=2, Data=2
can_rx_task2: received w=5.000000 x=6.000000 y=7.000000 z=8.000000
```

## Repository layout

```
can_messenger_from_my_gitlab/
├── Core/                     application code (main.c, FreeRTOS tasks)
├── Drivers/                  STM32 HAL and CMSIS
├── Middlewares/              FreeRTOS
├── freertos_can_queues.ioc   STM32CubeMX configuration
├── STM32F446RETX_FLASH.ld, STM32F446RETX_RAM.ld
└── Video/out.mp4             demo
```

## Author

**Aleksandra Popova**, RWTH Aachen University.
