#include "ui_weather.h"
#include "ui_manager.h"
#include "ui_model.h"

#include "lvgl.h"

static lv_obj_t *label_status;
static lv_obj_t *label_temp_value;
static lv_obj_t *label_hum_value;
static lv_obj_t *label_hint;
static lv_obj_t *label_net;

static char temp_text[16];
static char hum_text[16];

static void back_cb(lv_event_t *e)
{
    if(lv_event_get_code(e) == LV_EVENT_CLICKED)
    {
        ui_manager_goto_home();
    }
}

static lv_obj_t *create_metric_panel(lv_obj_t *parent,
                                     const char *title,
                                     lv_color_t accent,
                                     int16_t y)
{
    lv_obj_t *panel = lv_obj_create(parent);
    lv_obj_set_size(panel, 292, 76);
    lv_obj_align(panel, LV_ALIGN_TOP_MID, 0, y);
    lv_obj_clear_flag(panel, LV_OBJ_FLAG_SCROLLABLE);
    ui_manager_style_surface(panel, 12);
    lv_obj_set_style_pad_all(panel, 10, 0);

    lv_obj_t *caption = lv_label_create(panel);
    lv_label_set_text(caption, title);
    lv_obj_set_style_text_color(caption, accent, 0);
    lv_obj_set_style_text_font(caption, &lv_font_montserrat_12, 0);
    lv_obj_align(caption, LV_ALIGN_TOP_LEFT, 0, 0);

    lv_obj_t *value = lv_label_create(panel);
    lv_label_set_text(value, "--.-");
    lv_obj_set_style_text_color(value, lv_color_white(), 0);
    lv_obj_set_style_text_font(value, &lv_font_montserrat_20, 0);
    lv_obj_align(value, LV_ALIGN_BOTTOM_LEFT, 0, -2);

    return value;
}

static void format_temp_x10(char *buf, uint8_t len, int16_t value)
{
    uint16_t abs_value;

    if(value < 0)
    {
        abs_value = (uint16_t)(-value);
        lv_snprintf(buf, len, "-%d.%d C", abs_value / 10, abs_value % 10);
    }
    else
    {
        abs_value = (uint16_t)value;
        lv_snprintf(buf, len, "%d.%d C", abs_value / 10, abs_value % 10);
    }
}

void ui_weather_create(void)
{
    lv_obj_t *scr = lv_scr_act();

    ui_manager_apply_screen_bg(scr);

    lv_obj_t *title = lv_label_create(scr);
    lv_label_set_text(title, "Temp & Humidity");
    lv_obj_set_style_text_color(title, lv_color_hex(UI_COLOR_TEXT), 0);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_16, 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 8);

    lv_obj_t *back = lv_btn_create(scr);
    lv_obj_set_size(back, 58, 28);
    lv_obj_align(back, LV_ALIGN_TOP_LEFT, 8, 6);
    ui_manager_style_button(back, 14);
    lv_obj_add_event_cb(back, back_cb, LV_EVENT_CLICKED, 0);

    lv_obj_t *back_label = lv_label_create(back);
    lv_label_set_text(back_label, "Back");
    lv_obj_set_style_text_color(back_label, lv_color_hex(UI_COLOR_TEXT), 0);
    lv_obj_center(back_label);

    label_status = lv_label_create(scr);
    lv_label_set_text(label_status, "AHT20 WAIT");
    lv_obj_set_style_text_color(label_status, lv_color_hex(UI_COLOR_WARNING), 0);
    lv_obj_set_style_text_font(label_status, &lv_font_montserrat_12, 0);
    lv_obj_align(label_status, LV_ALIGN_TOP_RIGHT, -10, 14);

    label_temp_value = create_metric_panel(scr,
                                           "TEMPERATURE",
                                           lv_color_hex(0xFFB35A),
                                           45);

    label_hum_value = create_metric_panel(scr,
                                          "HUMIDITY",
                                          lv_color_hex(0x41D6C3),
                                          128);

    label_hint = lv_label_create(scr);
    lv_label_set_text(label_hint, "AHT20 not connected");
    lv_obj_set_style_text_color(label_hint, lv_color_hex(UI_COLOR_TEXT_MUTED), 0);
    lv_obj_set_style_text_font(label_hint, &lv_font_montserrat_12, 0);
    lv_obj_align(label_hint, LV_ALIGN_TOP_MID, 0, 211);

    label_net = lv_label_create(scr);
    lv_obj_set_style_text_color(label_net, lv_color_hex(UI_COLOR_TEXT_SOFT), 0);
    lv_obj_set_style_text_font(label_net, &lv_font_montserrat_12, 0);
    lv_obj_align(label_net, LV_ALIGN_TOP_MID, 0, 226);

    ui_weather_refresh();
}

void ui_weather_refresh(void)
{
    const ui_weather_data_t *d = ui_model_get_weather();
    const char *sensor;

    if(label_temp_value == 0 || label_hum_value == 0)
    {
        return;
    }

    sensor = (d->sensor != 0) ? d->sensor : "AHT20";

    if(d->sensor_online)
    {
        format_temp_x10(temp_text, sizeof(temp_text), d->temp_x10);
        lv_snprintf(hum_text,
                    sizeof(hum_text),
                    "%d.%d %%",
                    d->hum_x10 / 10,
                    d->hum_x10 % 10);

        lv_label_set_text_static(label_temp_value, temp_text);
        lv_label_set_text_static(label_hum_value, hum_text);
        lv_label_set_text_fmt(label_status, "%s ONLINE", sensor);
        lv_label_set_text(label_hint, "Indoor reading ready");

        lv_obj_set_style_text_color(label_temp_value, lv_color_hex(UI_COLOR_TEXT), 0);
        lv_obj_set_style_text_color(label_hum_value, lv_color_hex(UI_COLOR_TEXT), 0);
        lv_obj_set_style_text_color(label_status, lv_color_hex(UI_COLOR_SUCCESS), 0);
    }
    else
    {
        lv_label_set_text(label_temp_value, "--.- C");
        lv_label_set_text(label_hum_value, "--.- %");
        lv_label_set_text_fmt(label_status, "%s WAIT", sensor);
        lv_label_set_text(label_hint, "AHT20 not connected");

        lv_obj_set_style_text_color(label_temp_value, lv_color_hex(UI_COLOR_TEXT_SOFT), 0);
        lv_obj_set_style_text_color(label_hum_value, lv_color_hex(UI_COLOR_TEXT_SOFT), 0);
        lv_obj_set_style_text_color(label_status, lv_color_hex(UI_COLOR_WARNING), 0);
    }

    lv_label_set_text_fmt(label_net, "Source: %s", d->net);
}
