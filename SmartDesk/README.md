# SmartDesk 桌面终端

第一阶段目标是让 Linux 收到 STM32 的温湿度数据。当前可用模拟数据练习，尚未绑定具体板卡。

## 在 Linux 下运行

    gcc -std=c11 -Wall -Wextra -O2 desk.c -o desk
    ./desk --demo | ./desk
    ./desk /dev/ttyUSB0

最后一条用于硬件联调，设备名换成实际的串口。请使用空闲串口，程序会更改它的串口配置。按 Ctrl+C 退出。

## 在 Windows PowerShell 下运行模拟

    gcc -std=c11 -Wall -Wextra desk.c -o desk.exe
    .\desk.exe --demo | .\desk.exe

## 第一个练习

先单独运行 --demo 看原始数据，再通过管道交给接收程序。试着手动输入 ENV,7,-125,6020 并回车，预期显示 -1.25 C 和 60.20 %RH。把最后一项改成 10001，观察报错，再输入正常帧。阅读 desk.c 的 feed，思考为什么一次 read 不能当成一整帧。

## STM32 端约定

UART 115200 8N1，无流控。每秒一帧 ASCII，格式为 ENV,序号,温度百分之一摄氏度,相对湿度百分之一百分点，末尾 LF，也接受 CRLF。序号从 0 到 65535 循环。当前只做语法和范围检查，未加校验和。

将 desk.h 加入 STM32 工程。在每秒触发的任务里先用固定值验证通信，之后换成传感器读数。下面假设使用 STM32 HAL 和 huart1。

    static uint16_t seq;
    char buf[64];
    int n = encode(buf, sizeof buf, (Sample){seq, 2350, 5620});
    if (n > 0 && HAL_UART_Transmit(&huart1, (uint8_t *)buf, n, 100) == HAL_OK)
        ++seq;

## 第一版硬件计划

1. 用现成 Linux 板或 Linux 电脑搭配 STM32 开发板。先核对两端 UART 电平和引脚，再接 STM32 TX 到接收端 RX，连接公共地。各板独立供电，暂不连接电源脚。
2. STM32 通过 I2C 读取 SHT30，接旋转编码器。Linux 负责时间、SQLite 历史记录和界面。先验证串口，再接传感器，最后接屏。
3. 确定 Linux 板、屏幕和 STM32 型号后再画底板。预留 SWD、串口测试点和电源测试点。温湿度传感器放在通风板边，远离主控和稳压器。
4. 连续采集一小时，检查序号是否连续。拔掉串口后确认程序能报告断开。下一阶段实现自动重连和数据入库。
