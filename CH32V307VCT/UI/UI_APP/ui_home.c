//主页面

#include "ui_home.h"
#include "ui_manager.h"
#include "lvgl.h"

static void btn_usb_cb(lv_event_t *e)
{
    if(lv_event_get_code(e) == LV_EVENT_CLICKED)
    {
        ui_manager_goto_usb();
    }
}

static void btn_weather_cb(lv_event_t *e)
{
    if(lv_event_get_code(e) == LV_EVENT_CLICKED)
    {
        ui_manager_goto_weather();
    }
}

static void btn_pomodoro_cb(lv_event_t *e)
{
    if(lv_event_get_code(e) == LV_EVENT_CLICKED)
    {
        ui_manager_goto_pomodoro();
    }
}

static lv_obj_t *home_create_button(lv_obj_t *parent,
                                    const char *title,
                                    const char *sub,
                                    int16_t y,
                                    lv_event_cb_t cb)
{
    lv_obj_t *btn = lv_btn_create(parent);
    lv_obj_set_size(btn, 280, 50);
    lv_obj_align(btn, LV_ALIGN_TOP_MID, 0, y);
    lv_obj_add_event_cb(btn, cb, LV_EVENT_CLICKED, 0);

    ui_manager_style_surface(btn, 12);

    lv_obj_t *t = lv_label_create(btn);
    lv_label_set_text(t, title);
    lv_obj_set_style_text_color(t, lv_color_hex(UI_COLOR_TEXT), 0);
    lv_obj_align(t, LV_ALIGN_TOP_LEFT, 6, 3);

    lv_obj_t *s = lv_label_create(btn);
    lv_label_set_text(s, sub);
    lv_obj_set_style_text_color(s, lv_color_hex(UI_COLOR_TEXT_MUTED), 0);
    lv_obj_align(s, LV_ALIGN_BOTTOM_LEFT, 6, -3);

    return btn;
}

void ui_home_create(void)
{
    lv_obj_t *scr = lv_scr_act();

    ui_manager_apply_screen_bg(scr);

    lv_obj_t *title = lv_label_create(scr);
    lv_label_set_text(title, "Smart USB Hub");
    lv_obj_set_style_text_color(title, lv_color_hex(UI_COLOR_TEXT), 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 10);

    lv_obj_t *sub = lv_label_create(scr);
    lv_label_set_text(sub, "CH32V307 Control Center");
    lv_obj_set_style_text_color(sub, lv_color_hex(UI_COLOR_TEXT_SOFT), 0);
    lv_obj_align(sub, LV_ALIGN_TOP_MID, 0, 32);

    home_create_button(scr,
                       "USB Hub",
                       "Voltage / Current / Power / Switch",
                       62,
                       btn_usb_cb);

    home_create_button(scr,
                       "Weather",
                       "Today / Temperature / Humidity",
                       120,
                       btn_weather_cb);

    home_create_button(scr,
                       "Pomodoro",
                       "Focus timer / Start / Pause",
                       178,
                       btn_pomodoro_cb);
}
