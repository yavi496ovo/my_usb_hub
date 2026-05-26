#ifndef __UI_USB_DETAIL_H
#define __UI_USB_DETAIL_H

#include <stdint.h>
#include "lvgl.h"

void ui_usb_detail_show(lv_obj_t *parent, uint8_t port);
void ui_usb_detail_refresh(void);
void ui_usb_detail_release(void);

#endif