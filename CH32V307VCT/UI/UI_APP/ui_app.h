#ifndef __UI_APP_H
#define __UI_APP_H

#include "lvgl.h"


/**
 * @brief  初始化 UI 应用并加载主显示界面
 * @note   调用前请确保 lv_init() 和显示驱动已注册
 */
void ui_app_init(void);

/**
 * @brief  外部数据更新接口
 * @param  voltage: 实时电压值
 * @param  current: 实时电流值
 */
void ui_app_update_data(float voltage, float current);

void ui_app_update_data_safe(int32_t v_int, int32_t i_int);
//static void ui_style_init(void);
void UI_Init_Demo(void);
void UI_Test_Init(void);

#endif /* __UI_APP_H */