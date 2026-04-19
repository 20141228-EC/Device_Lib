#ifndef __COM_H
#define __COM_H

#include "cmsis_os.h"

#include "CRC.h"
#include "usart.h"
#include <string.h>

void Buy_Ammo_100(void);
void Buy_Ammo_15(void);
void Buy_HP(void);
void Remote_buy_ammo_100(void);
void Remote_buy_ammo_10(void);
void single_key(int key_value);
void double_key(int key_value1, int key_value2);
void mouse_and_key(int key_value, int left, int right);

#endif
