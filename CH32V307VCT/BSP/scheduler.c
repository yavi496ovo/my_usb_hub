#include "scheduler.h"
#include "bsp_ina219.h"

uint8_t task_num;

typedef struct
{
    void (*task_func)(void);
    uint32_t period_ms;
    uint32_t last_run;
} task_t;

task_t task_list[] =
{
    // { Task_TouchScan,      10,   0 },   // 触摸扫描
    // { Task_USBPower,       50,   0 },   // USB功率保护
    {Task_INA219Scan,    100,   0 }  // 电流电压采样
    // { Task_UIUpdate,      100,   0 },   // UI刷新数据
    // { Task_Pomodoro,     1000,   0 },   // 番茄钟
    // { Task_Weather,     5000,   0 },   // 天气/温湿度
    // { Task_Standby,      500,   0 },   // 待机检测
};

void scheduler_init()
{
    task_num = sizeof(task_list) / sizeof(task_t);
}

void scheduler_run(void)
{
    uint32_t now = millis();

    for(uint8_t i = 0; i < task_num; i++)
    {
        if(now - task_list[i].last_run >= task_list[i].period_ms)
        {
            task_list[i].last_run = now;
            task_list[i].task_func();
        }
    }
}
