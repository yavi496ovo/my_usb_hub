#ifndef __UI_MANAGER_H
#define __UI_MANAGER_H

#include <stdint.h>
#include "lvgl.h"

#define UI_COLOR_BG_TOP         0x070A0F
#define UI_COLOR_BG_BOTTOM      0x151B25
#define UI_COLOR_SURFACE_1      0x161D28
#define UI_COLOR_SURFACE_2      0x1C2431
#define UI_COLOR_SURFACE_3      0x222C3A
#define UI_COLOR_BORDER         0x2D394A
#define UI_COLOR_TEXT           0xF2F5FA
#define UI_COLOR_TEXT_MUTED     0xA4B0BC
#define UI_COLOR_TEXT_SOFT      0x728091
#define UI_COLOR_ACCENT         0x52E0C4
#define UI_COLOR_ACCENT_ALT     0x7AB8FF
#define UI_COLOR_SUCCESS        0x3ED6A8
#define UI_COLOR_WARNING        0xFFC470
#define UI_COLOR_DANGER         0xFF6B7A
#define UI_COLOR_SURFACE_OK     0x142A23
#define UI_COLOR_SURFACE_WARN   0x332129
#define UI_COLOR_SURFACE_IDLE   0x1B232E

typedef enum
{
    UI_PAGE_HOME = 0,
    UI_PAGE_USB,
    UI_PAGE_WEATHER,
    UI_PAGE_POMODORO
} ui_page_t;

void ui_manager_init(void);
void ui_manager_goto_home(void);
void ui_manager_goto_usb(void);
void ui_manager_goto_weather(void);
void ui_manager_goto_pomodoro(void);
void ui_manager_refresh(void);
void ui_manager_apply_screen_bg(lv_obj_t *obj);
void ui_manager_style_surface(lv_obj_t *obj, lv_coord_t radius);
void ui_manager_style_button(lv_obj_t *obj, lv_coord_t radius);

#endif
