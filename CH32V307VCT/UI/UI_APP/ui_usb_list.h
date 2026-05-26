#ifndef __UI_USB_LIST_H
#define __UI_USB_LIST_H

#include "lvgl.h"

void ui_usb_list_create(lv_obj_t *parent);
void ui_usb_list_refresh(void);
void ui_usb_list_release(void);

#endif