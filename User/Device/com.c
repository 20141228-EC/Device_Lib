#include "COM_Task.h"

extern union
{
    Interactive_Frame_t Frame;
    uint8_t InteractiveFrameBuffer[17];
} Interactive_Frame;

// 左上是零点，和电脑画图工具统一
#define X100 1216
#define Y100 589    //hero+10
#define X50 1157    //hero+5
#define Y50 589
#define X_OK 959
#define Y_OK 685
#define XYES 905
#define YYES 578

custom_client_data_t custom_client_data;

static void base_operate(int key_value1, int key_value2, int x_position, int mouse_left, int y_position, int mouse_right)
{
    custom_client_data.key_value1 = key_value1;
    custom_client_data.key_value2 = key_value2;
    custom_client_data.x_position = x_position;
    custom_client_data.mouse_left = mouse_left;
    custom_client_data.y_position = y_position;
    custom_client_data.mouse_right = mouse_right;
    memcpy(Interactive_Frame.InteractiveFrameBuffer + JUDGE_DATA_OFFSET, &custom_client_data, sizeof(custom_client_data_t));
    Append_CRC_Check_Sum(Interactive_Frame.InteractiveFrameBuffer, Interactive_Frame.InteractiveFrameBuffer[1]);
    HAL_UART_Transmit(&huart1, Interactive_Frame.InteractiveFrameBuffer, (Interactive_Frame.InteractiveFrameBuffer[1] + 9), 0xff);
}

static void none_operate()
{
    custom_client_data.key_value1 = 0;
    custom_client_data.key_value2 = 0;
    custom_client_data.x_position = 0;
    custom_client_data.mouse_left = 0;
    custom_client_data.y_position = 0;
    custom_client_data.mouse_right = 0;
    memcpy(Interactive_Frame.InteractiveFrameBuffer + JUDGE_DATA_OFFSET, &custom_client_data, sizeof(custom_client_data_t));
    Append_CRC_Check_Sum(Interactive_Frame.InteractiveFrameBuffer, Interactive_Frame.InteractiveFrameBuffer[1]);
    HAL_UART_Transmit(&huart1, Interactive_Frame.InteractiveFrameBuffer, (Interactive_Frame.InteractiveFrameBuffer[1] + 9), 0xff);
}

void Buy_Ammo_100()
{
    base_operate(79, 0, 0, 0, 0, 0);//按键O
    osDelay(30);

    none_operate();
    osDelay(30);

    //	+100
    base_operate(0, 0, X100, 0, Y100, 0);
    osDelay(50);

    base_operate(0, 0, X100, 1, Y100, 0);
    osDelay(50);

    base_operate(0, 0, X100, 0, Y100, 0);
    osDelay(50);

    //	确认
    base_operate(0, 0, XYES, 0, YYES, 0);
    osDelay(50);

    base_operate(0, 0, XYES, 1, YYES, 0);
    osDelay(50);

    base_operate(0, 0, XYES, 0, YYES, 0);
    osDelay(100);

    // 是
    base_operate(0, 0, XYES, 0, YYES, 0);
    osDelay(50);

    base_operate(0, 0, XYES, 1, YYES, 0);
    osDelay(50);

    base_operate(0, 0, XYES, 0, YYES, 0);
    osDelay(50);

    // O
    base_operate(79, 0, 0, 0, 0, 0);
    osDelay(30);

    none_operate();
    osDelay(30);
}

void Remote_buy_ammo_100()
{
    base_operate(72, 0, 0, 0, 0, 0);//按键H
    osDelay(30);

    none_operate();
    osDelay(30);

    base_operate(17, 50, 0, 0, 0, 0);//CTRL+2    远程买弹
    osDelay(30);

    none_operate();
    osDelay(30);

    base_operate(89, 0, 0, 0, 0, 0);//按键Y
    osDelay(30);

    none_operate();
    osDelay(30);
}

void Remote_buy_ammo_10()
{
    base_operate(72, 0, 0, 0, 0, 0); // 按键H
    osDelay(30);

    none_operate();
    osDelay(30);

    base_operate(17, 50, 0, 0, 0, 0); // CTRL+3    远程买弹
    osDelay(30);

    none_operate();
    osDelay(30);

    base_operate(89, 0, 0, 0, 0, 0); // 按键Y
    osDelay(30);

    none_operate();
    osDelay(30);
}

void Buy_Ammo_15()
{
    base_operate(79, 0, 0, 0, 0, 0); // 按键O
    osDelay(30);

    none_operate();
    osDelay(30);

    //	+100
    base_operate(0, 0, X100, 0, Y100, 0);
    osDelay(50);

    base_operate(0, 0, X100, 1, Y100, 0);
    osDelay(50);

    base_operate(0, 0, X100, 0, Y100, 0);
    osDelay(50);

    //	确认
    base_operate(0, 0, XYES, 0, YYES, 0);
    osDelay(50);

    base_operate(0, 0, XYES, 1, YYES, 0);
    osDelay(50);

    base_operate(0, 0, XYES, 0, YYES, 0);
    osDelay(100);

    // 是
    base_operate(0, 0, XYES, 0, YYES, 0);
    osDelay(50);

    base_operate(0, 0, XYES, 1, YYES, 0);
    osDelay(50);

    base_operate(0, 0, XYES, 0, YYES, 0);
    osDelay(50);


    //+50
    base_operate(0, 0, X50, 0, Y50, 0);
    osDelay(50);

    base_operate(0, 0, X50, 1, Y50, 0);
    osDelay(50);

    base_operate(0, 0, X50, 0, Y50, 0);
    osDelay(50);

    //	确认
    base_operate(0, 0, XYES, 0, YYES, 0);
    osDelay(50);

    base_operate(0, 0, XYES, 1, YYES, 0);
    osDelay(50);

    base_operate(0, 0, XYES, 0, YYES, 0);
    osDelay(100);

    // 是
    base_operate(0, 0, XYES, 0, YYES, 0);
    osDelay(50);

    base_operate(0, 0, XYES, 1, YYES, 0);
    osDelay(50);

    base_operate(0, 0, XYES, 0, YYES, 0);
    osDelay(50);

    // O
    base_operate(79, 0, 0, 0, 0, 0);
    osDelay(30);

    none_operate();
    osDelay(30);
}

void Buy_HP()
{
    base_operate(72, 0, 0, 0, 0, 0); // 按键H
    osDelay(30);

    none_operate();
    osDelay(30);

    base_operate(17, 49, 0, 0, 0, 0); // CTRL+1    买血
    osDelay(30);

    none_operate();
    osDelay(30);

    base_operate(89, 0, 0, 0, 0, 0); // 按键Y
    osDelay(30);

    none_operate();
    osDelay(30);
}

void single_key(int key_value)
{
    none_operate();
    osDelay(30);

    base_operate(key_value, 0, 0, 0, 0, 0);
    osDelay(30);

    none_operate();
    osDelay(30);
}

void double_key(int key_value1, int key_value2)
{
    none_operate();
    osDelay(30);

    base_operate(key_value1, key_value2, 0, 0, 0, 0);
    osDelay(30);

    none_operate();
    osDelay(30);
}

void mouse_and_key(int key_value, int left, int right)
{
    none_operate();
    osDelay(30);

    base_operate(key_value, 0, 0, left, 0, right);
    osDelay(30);

    none_operate();
    osDelay(30);
}
