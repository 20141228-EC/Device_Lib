/* Includes ------------------------------------------------------------------*/
#include "COM_Task.h"

/*--Define---------------------------------------------------------------------------*/
// 1.zyq 2.lwc 3.lyy 4.wq
#define ID 3

/* Exported functions --------------------------------------------------------*/

extern custom_client_data_t custom_client_data;

extern uint8_t key0_num;
extern uint8_t key1_num;
extern uint8_t key2_num;
extern uint8_t key3_num;
extern uint8_t key4_num;

void StartCOMTask(void const * argument)
{
    Interactive_Frame_Init();

    custom_client_data.reserved=0;
		
    for(;;)
		{
			#if ID == 1
			if(key0_num != 0)
			{
				//一键买弹
				Buy_Ammo_100();
				// //自定义一键调头
				// single_key(R);
				osDelay(120);
				key0_num--;
			}

			if(key1_num != 0)
			{
				//远程买弹100
				Remote_buy_ammo_100();
				osDelay(120);
				key1_num--;
			}

			if(key2_num != 0)
			{
				Buy_HP();
				osDelay(120);
				key2_num--;
			}
			#elif ID == 2
			if(key0_num != 0)
			{
				//一键买弹
				Buy_Ammo_100();
				// //自定义一键调头
				// single_key(R);
				osDelay(120);
				key0_num--;
			}

			if (key1_num != 0)
			{
				//远程买弹100
				Remote_buy_ammo_100();
				osDelay(120);
				key1_num--;
			}
			
			if(key2_num != 0)
			{
				//买血
				Buy_HP();
				osDelay(120);
				key2_num--;
			}

			if(key3_num != 0)
			{
				//自定义特殊自救
				single_key(Z);
				single_key(0);
				single_key(Z);
				single_key(0);
				single_key(Z);
				single_key(0);
				single_key(Z);
				single_key(0);
				single_key(Z);
				single_key(0);
				osDelay(120);
				key3_num--;
			}
			#elif ID == 3
			if(key0_num != 0)
			{
				//一键买弹15
				Buy_Ammo_15();
				// single_key(R);
				osDelay(120);
				key0_num--;
			}

			if(key1_num != 0)
			{
				Remote_buy_ammo_10();
				osDelay(120);
				key1_num--;
			}

			if(key2_num != 0)
			{
				Buy_HP();
				osDelay(120);
				key2_num--;
			}

			#elif ID == 4
			if(key0_num != 0)
			{
				single_key(M);
				single_key(0);
				osDelay(120);
				key0_num--;
			}

			if(key1_num != 0)
			{
				//呼叫空中支援
				single_key(H);
				single_key(0);
				double_key(CTRL, 2);
				single_key(0);
				osDelay(120);
				key1_num--;
			}

			if(key2_num != 0)
			{
				//自定义1
				mouse_and_key(R, 0, 1);
				osDelay(120);
				key2_num--;
			}

			if(key3_num != 0)
			{
				//自定义2
				mouse_and_key(G, 0, 1);
				osDelay(120);
				key3_num--;
			}

			if(key4_num != 0)
			{
				//自定义3
				mouse_and_key(C, 0, 1);
				osDelay(120);
				key4_num--;
			}
			#endif
				osDelay(1);
 
		}
		
}

