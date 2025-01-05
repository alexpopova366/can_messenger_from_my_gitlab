# BNO pack messenger with queues

<!-- <video src="Video/out.mp4" controls title="Title"></video> -->

![Demo](Video/out.mp4)

## Тестовый проект для платы STM32F446RE 

В проекте тестируется приемо-передача по CAN1/CAN2 (плата передает и принимает). Передача происходит из двух потоков bno1_generator_task и bno2_generator_task через очередь.
Далее can1_tx_task посылает в CAN1. 
Из CAN1 пакеты распределяются по очередям и обрабатываются в can_rx_task1 и can_rx_task2.
Печать логов происходит через отдельный таск uart_transmit_task 
 

## Запуск

Для просмотра результатов прием-передачи надо запустить терминал послеовательного порта на скорости 115200:

```bash
screen /dev/ttyACM0 115200
```

Для начала передачи надо нажать на синюю кнопку. 

В итогу в терминале будет показано сообщение о нажаии на кнопку, передаче сообщения, и приеме сообщения

```bash
can1_tx_task to can1: ID=1, Data=1
RxFifo0MsgPendingCallback: ID=1, Data=1 pushed to queue 1
can_rx_task1: received w=1.000000 x=2.000000 y=3.000000 z=4.000000 
bno2_generator_task to tx_main_queue: TargetID=2, DataID=2
RxFifo0MsgPendingCallback: ID=2, Data=2 pushed to queue 2
RxFifo0MsgPendingCallback: ID=2, Data=2 pushed to queue 2
RxFifo0MsgPendingCallback: ID=2, Data=2 pushed to queue 2
RxFifo0MsgPendingCallback: ID=2, Data=2 pushed to queue 2
RxFifo0MsgPendingCallback: ID=2, Data=2 pushed to queue 2
RxFifo0MsgPendingCallback: ID=2, Data=2 pushed to queue 2
RxFifo0MsgPendingCallback: ID=2, Data=2 pushed to queue 2
can1_tx_task to can1: ID=2, Data=2
RxFifo0MsgPendingCallback: ID=2, Data=2 pushed to queue 2
can_rx_task2: received w=5.000000 x=6.000000 y=7.000000 z=8.000000 
bno1_generator_task to tx_main_queue: TargetID=1, DataID=1
RxFifo0MsgPendingCallback: ID=1, Data=1 pushed to queue 1
RxFifo0MsgPendingCallback: ID=1, Data=1 pushed to queue 1
RxFifo0MsgPendingCallback: ID=1, Data=1 pushed to queue 1
RxFifo0MsgPendingCallback: ID=1, Data=1 pushed to queue 1
RxFifo0MsgPendingCallback: ID=1, Data=1 pushed to queue 1
RxFifo0MsgPendingCallback: ID=1, Data=1 pushed to queue 1
RxFifo0MsgPendingCallback: ID=1, Data=1 pushed to queue 1
```


<!-- [def]: "Video/out.mp4" -->
