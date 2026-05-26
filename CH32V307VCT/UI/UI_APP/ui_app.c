
#include "lvgl.h"
#include "lv_conf.h"
#include "ui_app.h"

// 内部私有组件指针
// static lv_obj_t * main_cont;
// static lv_obj_t * lbl_volt_val;
// static lv_obj_t * lbl_curr_val;
// static lv_obj_t * bar_energy;
// static lv_style_t style_card;
/* LVGL 页面对象 */
extern lv_obj_t * screen1; // 声明：变量在别处
extern lv_obj_t * screen2; // 声明：变量在别处

/**
 * @brief 初始化赛博风格样式
 */
// static void ui_style_init(void) {
//     lv_style_init(&style_card);
//     lv_style_set_bg_color(&style_card, lv_color_make(30, 35, 45)); // 深蓝色质感
//     lv_style_set_border_color(&style_card, lv_color_make(0, 180, 255)); // 冰蓝边框
//     lv_style_set_border_width(&style_card, 1);
//     lv_style_set_radius(&style_card, 4);
//     lv_style_set_shadow_width(&style_card, 10);
//     lv_style_set_shadow_color(&style_card, lv_color_make(0, 100, 250));
//     lv_style_set_shadow_opa(&style_card, LV_OPA_30);
// }

// void ui_app_init(void) {
//     ui_style_init();
//     lv_obj_t * scr = lv_scr_act();
//     lv_obj_set_style_bg_color(scr, lv_color_black(), 0); // 纯黑底色

//     /* 1. 顶部状态栏装饰 */
//     lv_obj_t * line = lv_line_create(scr);
//     static lv_point_t line_pts[] = {{0, 0}, {320, 0}};
//     lv_line_set_points(line, line_pts, 2);
//     lv_obj_set_style_line_width(line, 4, 0);
//     lv_obj_set_style_line_color(line, lv_color_make(0, 255, 255), 0);
//     lv_obj_align(line, LV_ALIGN_TOP_MID, 0, 0);

//     /* 2. 主体监测卡片 */
//     main_cont = lv_obj_create(scr);
//     lv_obj_set_size(main_cont, 290, 180);
//     lv_obj_align(main_cont, LV_ALIGN_CENTER, 0, 10);
//     lv_obj_add_style(main_cont, &style_card, 0);

//     /* 3. 电压显示部分 */
//     lv_obj_t * t1 = lv_label_create(main_cont);
//     lv_label_set_text(t1, "BUS VOLTAGE");
//     lv_obj_set_style_text_color(t1, lv_color_make(150, 150, 170), 0);
//     lv_obj_set_style_text_font(t1, &lv_font_montserrat_12, 0);
//     lv_obj_align(t1, LV_ALIGN_TOP_LEFT, 10, 10);

//     lbl_volt_val = lv_label_create(main_cont);
//     lv_label_set_text(lbl_volt_val, "0.00 V");
//     lv_obj_set_style_text_color(lbl_volt_val, lv_color_make(255, 230, 0), 0); // 鲜黄色
//     lv_obj_set_style_text_font(lbl_volt_val, &lv_font_montserrat_20, 0);
//     lv_obj_align(lbl_volt_val, LV_ALIGN_TOP_LEFT, 10, 30);

//     /* 4. 电流显示部分 */
//     lv_obj_t * t2 = lv_label_create(main_cont);
//     lv_label_set_text(t2, "LOAD CURRENT");
//     lv_obj_set_style_text_color(t2, lv_color_make(150, 150, 170), 0);
//     lv_obj_align(t2, LV_ALIGN_TOP_LEFT, 10, 75);

//     lbl_curr_val = lv_label_create(main_cont);
//     lv_label_set_text(lbl_curr_val, "0.00 A");
//     lv_obj_set_style_text_color(lbl_curr_val, lv_color_make(0, 255, 120), 0); // 翠绿色
//     lv_obj_set_style_text_font(lbl_curr_val, &lv_font_montserrat_20, 0);
//     lv_obj_align(lbl_curr_val, LV_ALIGN_TOP_LEFT, 10, 95);

//     /* 5. 右侧竖状进度条 (能量比率) */
//     bar_energy = lv_bar_create(main_cont);
//     lv_obj_set_size(bar_energy, 20, 130);
//     lv_obj_align(bar_energy, LV_ALIGN_RIGHT_MID, -10, 0);
//     lv_obj_set_style_bg_color(bar_energy, lv_color_make(50, 50, 60), 0);
//     lv_obj_set_style_bg_color(bar_energy, lv_color_make(0, 150, 255), LV_PART_INDICATOR);
//     lv_bar_set_range(bar_energy, 0, 100);
// }

// void ui_app_update_data_safe(int32_t v_int, int32_t i_int) {
//     if (lbl_volt_val) {
//         lv_label_set_text_fmt(lbl_volt_val, "%d.%02d V", v_int / 100, v_int % 100);
//     }
//     if (lbl_curr_val) {
//         lv_label_set_text_fmt(lbl_curr_val, "%d.%02d A", i_int / 100, i_int % 100);
//     }
    
//     // 计算功率百分比 (假设20W满载)
//     int32_t power = (v_int * i_int) / 10000;
//     int32_t percent = (power * 100) / 20; 
//     if(percent > 100) percent = 100;
//     lv_bar_set_value(bar_energy, percent, LV_ANIM_ON);
// }





// static void btn_event_cb(lv_event_t * e) {
//     lv_obj_t * target = lv_event_get_target(e);
//     if(lv_scr_act() == screen1)
//         lv_scr_load_anim(screen2, LV_SCR_LOAD_ANIM_MOVE_LEFT, 500, 0, false);
//     else
//         lv_scr_load_anim(screen1, LV_SCR_LOAD_ANIM_MOVE_RIGHT, 500, 0, false);
// }

// void UI_Init_Demo(void) {
//     // 界面 1: 主页
//     screen1 = lv_obj_create(NULL);
//     lv_obj_set_style_bg_color(screen1, lv_color_hex(0x2196F3), 0); // 蓝色

//     lv_obj_t * btn1 = lv_btn_create(screen1);
//     lv_obj_set_size(btn1, 150, 50);
//     lv_obj_center(btn1);
//     lv_obj_add_event_cb(btn1, btn_event_cb, LV_EVENT_CLICKED, NULL);

//     lv_obj_t * label1 = lv_label_create(btn1);
//     lv_label_set_text(label1, "To Page 2");
//     lv_obj_center(label1);

//     // 界面 2: 温湿度页
//     screen2 = lv_obj_create(NULL);
//     lv_obj_set_style_bg_color(screen2, lv_color_hex(0x4CAF50), 0); // 绿色

//     lv_obj_t * label2 = lv_label_create(screen2);
//     lv_label_set_text(label2, "TEMP: 26.5 C\nHUMI: 55 %");
//     lv_obj_set_style_text_font(label2, &lv_font_montserrat_20, 0);
//     lv_obj_center(label2);
    
//     // 给界面2也加个返回按钮
//     lv_obj_t * btn2 = lv_btn_create(screen2);
//     lv_obj_align(btn2, LV_ALIGN_BOTTOM_MID, 0, -20);
//     lv_obj_add_event_cb(btn2, btn_event_cb, LV_EVENT_CLICKED, NULL);
//     lv_label_set_text(lv_label_create(btn2), "BACK");

//     lv_scr_load(screen1);
// }




static lv_obj_t *label;

static void btn_event_cb(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);

    if(code == LV_EVENT_CLICKED)
    {
        printf("clicked\r\n");
        lv_label_set_text(label, "Touched!");
    }
}

void UI_Test_Init(void)
{
    lv_obj_t *btn = lv_btn_create(lv_scr_act());
    lv_obj_set_size(btn, 140, 60);
    lv_obj_center(btn);
    lv_obj_add_event_cb(btn, btn_event_cb, LV_EVENT_CLICKED, NULL);

    label = lv_label_create(btn);
    lv_label_set_text(label, "Click me");
    lv_obj_center(label);
}