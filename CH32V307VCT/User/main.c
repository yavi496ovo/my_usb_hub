/********************************** (C) COPYRIGHT *******************************
* File Name          : main.c
* Author             : WCH
* Version            : V1.0.0
* Date               : 2021/06/06
* Description        : Main program body.
*********************************************************************************
* Copyright (c) 2021 Nanjing Qinheng Microelectronics Co., Ltd.
* Attention: This software (modified or not) and binary are used for
* microcontroller manufactured by Nanjing Qinheng Microelectronics.
*******************************************************************************/

/*
 *@Note
 USART Print debugging routine:
 USART1_Tx(PA9).
 This example demonstrates using USART1(PA9) as a print debug port output.

*/

#include "debug.h"
#include "lvgl.h"
#include "bsp_st7789.h"
#include "bsp_ft6336.h"
#include "lv_port_disp.h"
#include "lv_port_indev.h"
#include "ui_app.h"
#include "Timer.h"
#include "ui_model.h"
#include "ui_home.h"
#include "ui_manager.h"
#include "ui_usb_list.h"
#include "ui_weather.h"
#include "ui_pomodoro.h"
#include "bsp_ina219.h"
#include "scheduler.h"


/* Global typedef */

/* Global define */

/* Global Variable */


/*********************************************************************
 * @fn      main
 *
 * @brief   Main program.
 *
 * @return  none
 */
int main(void)
{
    uint32_t last_model_tick;

    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);
    Delay_Init();
    SystemCoreClockUpdate();
    USART_Printf_Init(115200);
    printf("SystemClk:%d\r\n", SystemCoreClock);
    printf("ChipID:%08x\r\n", DBGMCU_GetCHIPID());
    printf("This is printf example\r\n");

    Tim3_Init(1000 - 1, 96 - 1);
    ui_model_init();
    scheduler_init();

    ST7789_Init();

    FT6336_Pin_Test();
    Delay_Ms(500);
    FT6336_Init();

    INA219_InitAll();

    lv_init();
    lv_port_disp_init();
    lv_port_indev_init();

    ui_manager_init();

    last_model_tick = millis();

    while(1)
    {
        lv_timer_handler();
        ui_pomodoro_process_pending();
        scheduler_run();

        Delay_Ms(5);

        while((millis() - last_model_tick) >= 1000U)
        {
            last_model_tick += 1000U;

            ui_model_task_1s();
            ui_manager_refresh();
        }
    }
}

