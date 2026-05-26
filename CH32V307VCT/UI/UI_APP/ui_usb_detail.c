#include "ui_usb_detail.h"
#include "ui_manager.h"
#include "ui_model.h"
#include "bsp_ina219.h"
#include "misc/lv_async.h"

static lv_obj_t *detail_root;
static lv_obj_t *lb_title;
static lv_obj_t *lb_voltage;
static lv_obj_t *lb_current;
static lv_obj_t *lb_power;
static lv_obj_t *lb_limit;
static lv_obj_t *lb_state;
static lv_obj_t *slider_limit;
static lv_obj_t *sw_enable;
static lv_obj_t *btn_apply;
static lv_obj_t *btn_limit_down;
static lv_obj_t *btn_limit_up;
static lv_obj_t *panel_metrics;
static lv_obj_t *panel_control;

static uint8_t curr_port = 0;
static uint16_t setting_limit_ma = 2000;
static uint8_t limit_dirty = 0;
static uint8_t refreshing = 0;

static lv_style_t style_value;
static lv_style_t style_muted;
static uint8_t styles_ready = 0;

static char text_voltage[24];
static char text_current[24];
static char text_power[24];
static char text_limit[20];

#define USB_LIMIT_MIN_MA   100U
#define USB_LIMIT_MAX_MA   3000U
#define USB_LIMIT_STEP_MA  100U

static uint8_t usb_output_available(uint8_t port)
{
    return (USB_PWR_CTRL_ENABLE && (port < UI_USB_PORT_NUM)) ? 1U : 0U;
}

static void style_usb_switch(lv_obj_t *sw)
{
    if(sw == NULL)
    {
        return;
    }

    lv_obj_set_size(sw, 48, 24);
    lv_obj_set_style_anim_time(sw, 0, LV_PART_MAIN);
    lv_obj_set_style_bg_opa(sw, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_bg_color(sw, lv_color_hex(UI_COLOR_SURFACE_3), LV_PART_MAIN);
    lv_obj_set_style_border_width(sw, 1, LV_PART_MAIN);
    lv_obj_set_style_border_color(sw, lv_color_hex(UI_COLOR_BORDER), LV_PART_MAIN);
    lv_obj_set_style_radius(sw, LV_RADIUS_CIRCLE, LV_PART_MAIN);

    lv_obj_set_style_bg_opa(sw, LV_OPA_COVER, LV_PART_INDICATOR);
    lv_obj_set_style_bg_color(sw, lv_color_hex(UI_COLOR_ACCENT), LV_PART_INDICATOR);
    lv_obj_set_style_radius(sw, LV_RADIUS_CIRCLE, LV_PART_INDICATOR);

    lv_obj_set_style_bg_opa(sw, LV_OPA_COVER, LV_PART_KNOB);
    lv_obj_set_style_bg_color(sw, lv_color_hex(UI_COLOR_TEXT), LV_PART_KNOB);
    lv_obj_set_style_shadow_width(sw, 4, LV_PART_KNOB);
    lv_obj_set_style_shadow_color(sw, lv_color_hex(UI_COLOR_ACCENT), LV_PART_KNOB);
    lv_obj_set_style_shadow_opa(sw, LV_OPA_30, LV_PART_KNOB);
}

static void back_async(void *user_data)
{
    LV_UNUSED(user_data);
    ui_manager_goto_usb();
}

static uint16_t limit_clamp(uint16_t value)
{
    if(value < USB_LIMIT_MIN_MA)
    {
        return USB_LIMIT_MIN_MA;
    }

    if(value > USB_LIMIT_MAX_MA)
    {
        return USB_LIMIT_MAX_MA;
    }

    return value;
}

static void limit_preview_set(uint16_t value, lv_anim_enable_t anim)
{
    setting_limit_ma = limit_clamp(value);
    lv_snprintf(text_limit, sizeof(text_limit), "Limit: %umA", setting_limit_ma);

    if(lb_limit != NULL)
    {
        lv_label_set_text(lb_limit, text_limit);
    }

    if(slider_limit != NULL)
    {
        lv_slider_set_value(slider_limit, setting_limit_ma, anim);
    }
}

static void detail_styles_init(void)
{
    if(styles_ready)
    {
        return;
    }

    lv_style_init(&style_value);
    lv_style_set_text_color(&style_value, lv_color_hex(UI_COLOR_TEXT));
    lv_style_set_text_font(&style_value, &lv_font_montserrat_14);

    lv_style_init(&style_muted);
    lv_style_set_text_color(&style_muted, lv_color_hex(UI_COLOR_TEXT_MUTED));
    lv_style_set_text_font(&style_muted, &lv_font_montserrat_12);

    styles_ready = 1;
}

static void back_cb(lv_event_t *e)
{
    if(lv_event_get_code(e) == LV_EVENT_CLICKED)
    {
        lv_async_call(back_async, NULL);
    }
}

static void usb_switch_cb(lv_event_t *e)
{
    if(refreshing)
    {
        return;
    }

    if(lv_event_get_code(e) == LV_EVENT_VALUE_CHANGED)
    {
        const ui_usb_data_t *d = ui_model_get_usb(curr_port);
        uint8_t enabled = lv_obj_has_state(sw_enable, LV_STATE_CHECKED) ? 1 : 0;

        if(d == NULL || !usb_output_available(curr_port))
        {
            return;
        }

        ui_model_usb_set_enabled(curr_port, enabled);
        USBPower_SetEnabled(curr_port, enabled);
        ui_usb_detail_refresh();
    }
}

static void slider_cb(lv_event_t *e)
{
    if(refreshing)
    {
        return;
    }

    if(lv_event_get_code(e) == LV_EVENT_VALUE_CHANGED)
    {
        setting_limit_ma = (uint16_t)lv_slider_get_value(slider_limit);
        limit_dirty = 1;
        limit_preview_set(setting_limit_ma, LV_ANIM_OFF);
    }
}

static void limit_adjust(int16_t delta)
{
    int32_t next = (int32_t)setting_limit_ma + delta;

    if(next < (int32_t)USB_LIMIT_MIN_MA)
    {
        next = USB_LIMIT_MIN_MA;
    }
    else if(next > (int32_t)USB_LIMIT_MAX_MA)
    {
        next = USB_LIMIT_MAX_MA;
    }

    limit_dirty = 1;
    limit_preview_set((uint16_t)next, LV_ANIM_OFF);
}

static void limit_down_cb(lv_event_t *e)
{
    if(refreshing)
    {
        return;
    }

    if(lv_event_get_code(e) == LV_EVENT_CLICKED)
    {
        limit_adjust(-(int16_t)USB_LIMIT_STEP_MA);
    }
}

static void limit_up_cb(lv_event_t *e)
{
    if(refreshing)
    {
        return;
    }

    if(lv_event_get_code(e) == LV_EVENT_CLICKED)
    {
        limit_adjust((int16_t)USB_LIMIT_STEP_MA);
    }
}

static void confirm_cb(lv_event_t *e)
{
    if(lv_event_get_code(e) == LV_EVENT_CLICKED)
    {
        const ui_usb_data_t *d = ui_model_get_usb(curr_port);
        if(d == NULL || !d->monitored)
        {
            return;
        }

        ui_model_usb_set_limit_ma(curr_port, setting_limit_ma);
        d = ui_model_get_usb(curr_port);
        if(d != NULL && d->enabled && d->online && d->ma > d->limit_ma)
        {
            USBPower_SetEnabled(curr_port, 0);
            ui_model_usb_trip_overload(curr_port);
        }

        limit_dirty = 0;
        ui_usb_detail_refresh();
    }
}

void ui_usb_detail_refresh(void)
{
    const ui_usb_data_t *d;

    if(detail_root == NULL)
    {
        return;
    }

    d = ui_model_get_usb(curr_port);
    if(d == NULL)
    {
        return;
    }

    refreshing = 1;

    lv_snprintf(text_voltage, sizeof(text_voltage), "Voltage  %u.%02u V", d->mv / 1000, (d->mv % 1000) / 10);
    lv_snprintf(text_current, sizeof(text_current), "Current  %u.%02u A", d->ma / 1000, (d->ma % 1000) / 10);
    lv_snprintf(text_power, sizeof(text_power), "Power    %u.%02u W", d->mw / 1000, (d->mw % 1000) / 10);

    lv_label_set_text(lb_voltage, text_voltage);
    lv_label_set_text(lb_current, text_current);
    lv_label_set_text(lb_power, text_power);

    if(!d->monitored || !d->online)
    {
        lv_label_set_text(lb_voltage, "Voltage  --.-- V");
        lv_label_set_text(lb_current, "Current  --.-- A");
        lv_label_set_text(lb_power, "Power    --.-- W");
    }

    if(limit_dirty == 0)
    {
        limit_preview_set(d->limit_ma, LV_ANIM_OFF);
    }

    if(d->enabled)
    {
        lv_obj_add_state(sw_enable, LV_STATE_CHECKED);
    }
    else
    {
        lv_obj_clear_state(sw_enable, LV_STATE_CHECKED);
    }

    if(usb_output_available(curr_port))
    {
        lv_obj_clear_state(sw_enable, LV_STATE_DISABLED);
    }
    else
    {
        lv_obj_add_state(sw_enable, LV_STATE_DISABLED);
    }

    if(d->monitored)
    {
        lv_obj_clear_state(slider_limit, LV_STATE_DISABLED);
        lv_obj_clear_state(btn_apply, LV_STATE_DISABLED);
        lv_obj_clear_state(btn_limit_down, LV_STATE_DISABLED);
        lv_obj_clear_state(btn_limit_up, LV_STATE_DISABLED);
    }
    else
    {
        lv_obj_add_state(slider_limit, LV_STATE_DISABLED);
        lv_obj_add_state(btn_apply, LV_STATE_DISABLED);
        lv_obj_add_state(btn_limit_down, LV_STATE_DISABLED);
        lv_obj_add_state(btn_limit_up, LV_STATE_DISABLED);
    }

    if(d->overload)
    {
        lv_label_set_text(lb_state, "Status: OVERLOAD TRIPPED");
        lv_obj_set_style_text_color(lb_state, lv_color_hex(UI_COLOR_DANGER), 0);
    }
    else if(!d->monitored)
    {
        if(d->enabled)
        {
            lv_label_set_text(lb_state, "Status: Output ON / No INA219");
            lv_obj_set_style_text_color(lb_state, lv_color_hex(UI_COLOR_SUCCESS), 0);
        }
        else
        {
            lv_label_set_text(lb_state, "Status: Output OFF / No INA219");
            lv_obj_set_style_text_color(lb_state, lv_color_hex(UI_COLOR_TEXT_MUTED), 0);
        }
    }
    else if(!d->online)
    {
        lv_label_set_text(lb_state, "Status: INA219 offline");
        lv_obj_set_style_text_color(lb_state, lv_color_hex(UI_COLOR_WARNING), 0);
    }
    else if(d->enabled)
    {
        lv_label_set_text(lb_state, "Status: Output ON");
        lv_obj_set_style_text_color(lb_state, lv_color_hex(UI_COLOR_SUCCESS), 0);
    }
    else
    {
        lv_label_set_text(lb_state, "Status: Output OFF");
        lv_obj_set_style_text_color(lb_state, lv_color_hex(UI_COLOR_TEXT_MUTED), 0);
    }

    refreshing = 0;
}

void ui_usb_detail_show(lv_obj_t *parent, uint8_t port)
{
    const ui_usb_data_t *d;
    lv_obj_t *btn_back;
    lv_obj_t *lbl_back;
    lv_obj_t *lbl_confirm;
    lv_obj_t *lbl_down;
    lv_obj_t *lbl_up;

    if(parent == NULL || port >= UI_USB_PORT_NUM)
    {
        return;
    }

    detail_styles_init();

    curr_port = port;
    limit_dirty = 0;
    d = ui_model_get_usb(curr_port);
    if(d == NULL)
    {
        return;
    }

    setting_limit_ma = d->limit_ma;

    detail_root = lv_obj_create(parent);
    lv_obj_remove_style_all(detail_root);
    lv_obj_set_size(detail_root, lv_pct(100), lv_pct(100));
    lv_obj_clear_flag(detail_root, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_opa(detail_root, LV_OPA_TRANSP, 0);

    lb_title = lv_label_create(detail_root);
    lv_label_set_text_fmt(lb_title, "USB%u Detail", (uint16_t)(curr_port + 1));
    lv_obj_set_style_text_color(lb_title, lv_color_hex(UI_COLOR_TEXT), 0);
    lv_obj_set_style_text_font(lb_title, &lv_font_montserrat_16, 0);
    lv_obj_align(lb_title, LV_ALIGN_TOP_MID, 0, 8);

    btn_back = lv_btn_create(detail_root);
    lv_obj_set_size(btn_back, 58, 28);
    lv_obj_align(btn_back, LV_ALIGN_TOP_LEFT, 8, 6);
    ui_manager_style_button(btn_back, 14);
    lv_obj_add_event_cb(btn_back, back_cb, LV_EVENT_CLICKED, NULL);
    lbl_back = lv_label_create(btn_back);
    lv_label_set_text(lbl_back, "Back");
    lv_obj_set_style_text_color(lbl_back, lv_color_hex(UI_COLOR_TEXT), 0);
    lv_obj_center(lbl_back);

    panel_metrics = lv_obj_create(detail_root);
    lv_obj_set_size(panel_metrics, 290, 120);
    lv_obj_align(panel_metrics, LV_ALIGN_TOP_MID, 0, 46);
    lv_obj_clear_flag(panel_metrics, LV_OBJ_FLAG_SCROLLABLE);
    ui_manager_style_surface(panel_metrics, 12);
    lv_obj_set_style_pad_all(panel_metrics, 14, 0);

    lb_voltage = lv_label_create(panel_metrics);
    lv_obj_add_style(lb_voltage, &style_value, 0);
    lv_obj_align(lb_voltage, LV_ALIGN_TOP_LEFT, 0, 0);

    lb_current = lv_label_create(panel_metrics);
    lv_obj_add_style(lb_current, &style_value, 0);
    lv_obj_align(lb_current, LV_ALIGN_TOP_LEFT, 0, 28);

    lb_power = lv_label_create(panel_metrics);
    lv_obj_add_style(lb_power, &style_value, 0);
    lv_obj_align(lb_power, LV_ALIGN_TOP_LEFT, 0, 56);

    sw_enable = lv_switch_create(panel_metrics);
    lv_obj_align(sw_enable, LV_ALIGN_TOP_RIGHT, 0, 2);
    style_usb_switch(sw_enable);
    lv_obj_add_event_cb(sw_enable, usb_switch_cb, LV_EVENT_VALUE_CHANGED, NULL);

    lb_state = lv_label_create(panel_metrics);
    lv_obj_add_style(lb_state, &style_muted, 0);
    lv_obj_align(lb_state, LV_ALIGN_BOTTOM_LEFT, 0, 0);

    panel_control = lv_obj_create(detail_root);
    lv_obj_set_size(panel_control, 290, 108);
    lv_obj_align(panel_control, LV_ALIGN_BOTTOM_MID, 0, -12);
    lv_obj_clear_flag(panel_control, LV_OBJ_FLAG_SCROLLABLE);
    ui_manager_style_surface(panel_control, 12);
    lv_obj_set_style_pad_all(panel_control, 14, 0);

    lb_limit = lv_label_create(panel_control);
    lv_obj_add_style(lb_limit, &style_muted, 0);
    lv_obj_align(lb_limit, LV_ALIGN_TOP_LEFT, 0, 4);

    btn_apply = lv_btn_create(panel_control);
    lv_obj_set_size(btn_apply, 78, 32);
    lv_obj_align(btn_apply, LV_ALIGN_TOP_RIGHT, 0, 0);
    ui_manager_style_button(btn_apply, 10);
    lv_obj_add_event_cb(btn_apply, confirm_cb, LV_EVENT_CLICKED, NULL);
    lbl_confirm = lv_label_create(btn_apply);
    lv_label_set_text(lbl_confirm, "Apply");
    lv_obj_set_style_text_color(lbl_confirm, lv_color_hex(UI_COLOR_TEXT), 0);
    lv_obj_center(lbl_confirm);

    btn_limit_down = lv_btn_create(panel_control);
    lv_obj_set_size(btn_limit_down, 34, 34);
    lv_obj_align(btn_limit_down, LV_ALIGN_BOTTOM_LEFT, 0, 0);
    ui_manager_style_button(btn_limit_down, 10);
    lv_obj_add_event_cb(btn_limit_down, limit_down_cb, LV_EVENT_CLICKED, NULL);
    lbl_down = lv_label_create(btn_limit_down);
    lv_label_set_text(lbl_down, LV_SYMBOL_MINUS);
    lv_obj_set_style_text_color(lbl_down, lv_color_hex(UI_COLOR_TEXT), 0);
    lv_obj_center(lbl_down);

    btn_limit_up = lv_btn_create(panel_control);
    lv_obj_set_size(btn_limit_up, 34, 34);
    lv_obj_align(btn_limit_up, LV_ALIGN_BOTTOM_RIGHT, 0, 0);
    ui_manager_style_button(btn_limit_up, 10);
    lv_obj_add_event_cb(btn_limit_up, limit_up_cb, LV_EVENT_CLICKED, NULL);
    lbl_up = lv_label_create(btn_limit_up);
    lv_label_set_text(lbl_up, LV_SYMBOL_PLUS);
    lv_obj_set_style_text_color(lbl_up, lv_color_hex(UI_COLOR_TEXT), 0);
    lv_obj_center(lbl_up);

    slider_limit = lv_slider_create(panel_control);
    lv_slider_set_range(slider_limit, USB_LIMIT_MIN_MA, USB_LIMIT_MAX_MA);
    lv_obj_set_size(slider_limit, 192, 18);
    lv_obj_align(slider_limit, LV_ALIGN_BOTTOM_MID, 0, -8);
    lv_obj_set_style_bg_opa(slider_limit, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_bg_color(slider_limit, lv_color_hex(UI_COLOR_SURFACE_3), LV_PART_MAIN);
    lv_obj_set_style_radius(slider_limit, LV_RADIUS_CIRCLE, LV_PART_MAIN);
    lv_obj_set_style_bg_opa(slider_limit, LV_OPA_COVER, LV_PART_INDICATOR);
    lv_obj_set_style_bg_color(slider_limit, lv_color_hex(UI_COLOR_ACCENT), LV_PART_INDICATOR);
    lv_obj_set_style_radius(slider_limit, LV_RADIUS_CIRCLE, LV_PART_INDICATOR);
    lv_obj_set_style_bg_opa(slider_limit, LV_OPA_COVER, LV_PART_KNOB);
    lv_obj_set_style_bg_color(slider_limit, lv_color_hex(UI_COLOR_TEXT), LV_PART_KNOB);
    lv_obj_set_style_border_width(slider_limit, 2, LV_PART_KNOB);
    lv_obj_set_style_border_color(slider_limit, lv_color_hex(UI_COLOR_ACCENT), LV_PART_KNOB);
    lv_obj_set_style_shadow_width(slider_limit, 6, LV_PART_KNOB);
    lv_obj_set_style_shadow_color(slider_limit, lv_color_hex(UI_COLOR_ACCENT), LV_PART_KNOB);
    lv_obj_set_style_shadow_opa(slider_limit, LV_OPA_30, LV_PART_KNOB);
    lv_obj_add_event_cb(slider_limit, slider_cb, LV_EVENT_VALUE_CHANGED, NULL);

    ui_usb_detail_refresh();
}

void ui_usb_detail_release(void)
{
    detail_root = NULL;
    lb_title = NULL;
    lb_voltage = NULL;
    lb_current = NULL;
    lb_power = NULL;
    lb_limit = NULL;
    lb_state = NULL;
    slider_limit = NULL;
    sw_enable = NULL;
    btn_apply = NULL;
    btn_limit_down = NULL;
    btn_limit_up = NULL;
    panel_metrics = NULL;
    panel_control = NULL;
}
