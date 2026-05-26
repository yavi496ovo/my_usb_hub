//界面切换

#include "ui_manager.h"
#include "lvgl.h"

#include "ui_home.h"
#include "ui_usb_list.h"
#include "ui_usb_detail.h"
#include "ui_weather.h"
#include "ui_pomodoro.h"

static ui_page_t current_page = UI_PAGE_HOME;

void ui_manager_apply_screen_bg(lv_obj_t *obj)
{
    if(obj == NULL)
    {
        return;
    }

    lv_obj_set_style_bg_color(obj, lv_color_hex(UI_COLOR_BG_TOP), 0);
    lv_obj_set_style_bg_grad_color(obj, lv_color_hex(UI_COLOR_BG_BOTTOM), 0);
    lv_obj_set_style_bg_grad_dir(obj, LV_GRAD_DIR_VER, 0);
    lv_obj_set_style_bg_opa(obj, LV_OPA_COVER, 0);
}

void ui_manager_style_surface(lv_obj_t *obj, lv_coord_t radius)
{
    if(obj == NULL)
    {
        return;
    }

    lv_obj_set_style_radius(obj, radius, 0);
    lv_obj_set_style_bg_color(obj, lv_color_hex(UI_COLOR_SURFACE_1), 0);
    lv_obj_set_style_bg_grad_color(obj, lv_color_hex(UI_COLOR_SURFACE_2), 0);
    lv_obj_set_style_bg_grad_dir(obj, LV_GRAD_DIR_VER, 0);
    lv_obj_set_style_bg_opa(obj, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(obj, 1, 0);
    lv_obj_set_style_border_color(obj, lv_color_hex(UI_COLOR_BORDER), 0);
    lv_obj_set_style_shadow_width(obj, 12, 0);
    lv_obj_set_style_shadow_color(obj, lv_color_hex(0x020406), 0);
    lv_obj_set_style_shadow_opa(obj, LV_OPA_30, 0);
    lv_obj_set_style_shadow_ofs_y(obj, 4, 0);
}

void ui_manager_style_button(lv_obj_t *obj, lv_coord_t radius)
{
    if(obj == NULL)
    {
        return;
    }

    ui_manager_style_surface(obj, radius);
    lv_obj_set_style_bg_color(obj, lv_color_hex(UI_COLOR_SURFACE_2), 0);
    lv_obj_set_style_bg_grad_color(obj, lv_color_hex(UI_COLOR_SURFACE_3), 0);
    lv_obj_set_style_shadow_width(obj, 8, 0);
    lv_obj_set_style_shadow_opa(obj, LV_OPA_20, 0);
}

static void ui_manager_clear(void)
{
    lv_obj_t *scr = lv_scr_act();

    ui_usb_list_release();
    ui_usb_detail_release();
    ui_pomodoro_release();
    lv_obj_clean(scr);
    lv_obj_clear_flag(scr, LV_OBJ_FLAG_SCROLLABLE);
    ui_manager_apply_screen_bg(scr);
}

void ui_manager_init(void)
{
    current_page = UI_PAGE_HOME;
    ui_manager_clear();
    ui_home_create();
}

void ui_manager_goto_home(void)
{
    current_page = UI_PAGE_HOME;
    ui_manager_clear();
    ui_home_create();
}

void ui_manager_goto_usb(void)
{
    current_page = UI_PAGE_USB;
    ui_manager_clear();
    ui_usb_list_create(lv_scr_act());
}

void ui_manager_goto_weather(void)
{
    current_page = UI_PAGE_WEATHER;
    ui_manager_clear();
    ui_weather_create();
}

void ui_manager_goto_pomodoro(void)
{
    current_page = UI_PAGE_POMODORO;
    ui_manager_clear();
    ui_pomodoro_create();
}

void ui_manager_refresh(void)
{
    if(current_page == UI_PAGE_USB)
    {
        ui_usb_list_refresh();
        ui_usb_detail_refresh();
    }
    else if(current_page == UI_PAGE_WEATHER)
    {
        ui_weather_refresh();
    }
    else if(current_page == UI_PAGE_POMODORO)
    {
        ui_pomodoro_refresh();
    }
}
