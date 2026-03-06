#include "zf_common_headfile.h"
#include "Control.h"

typedef enum {
    CMD_STOP = 0,
    CMD_FORWARD = 1,
    CMD_BACKWARD = 2,
    CMD_LEFT = 3,
    CMD_RIGHT = 4
} BluetoothCommand;

void Bluetooth_Command()
{
    uint8 command = 0;
    uint8 data[40] = {0};
    // 把debug uart当作bluetooth使用，简化重定义

    uint32 len = debug_read_ring_buffer(data, sizeof(data));
    if (len == 0) return;
    if (len > sizeof(data)) len = sizeof(data); // 防止越界
    for(uint32 i = 0; i < len; i++)
    {
        command = data[i];
        if (command < CMD_STOP || command > CMD_RIGHT) {
            // printf("Invalid command: %d\r\n", command); // 无效命令
            continue;
        }
        switch(command)
        {
            case CMD_FORWARD:
                // printf("Forward\r\n"); // 前进
                Control_Target(40, 0);
                break;
            case CMD_BACKWARD:
                // printf("Backward\r\n"); // 后退
                Control_Target(-40, 0);
                break;
            case CMD_LEFT:
                // printf("Left\r\n"); // 左转
                Control_Target(0, -50);
                break;
            case CMD_RIGHT:
                // printf("Right\r\n"); // 右转
                Control_Target(0, 50);
                break;
            case CMD_STOP:
                // printf("Stop\r\n");
                Control_Target(0, 0); // 停止
                break;
            default:
                break;
        }
    }
}
