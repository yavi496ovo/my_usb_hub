#include "ui_usb_list.h"
#include "ui_usb_detail.h"
#include "ui_manager.h"
#include "ui_model.h"
#include "bsp_ina219.h"
#include "misc/lv_async.h"

#define USB_CARD_W 142
#define USB_CARD_H 84
#define USB_CARD_X0 14
#define USB_CARD_Y0 42
#define USB_CARD_GAP_X 10
#define USB_CARD_GAP_Y 10

static lv_obj_t *usb_root;
static lv_obj_t *btn_usb[UI_USB_PORT_NUM];
static lv_obj_t *lb_title[UI_USB_PORT_NUM];
static lv_obj_t *lb_info[UI_USB_PORT_NUM];
static lv_obj_t *lb_state[UI_USB_PORT_NUM];
static lv_obj_t *sw_usb[UI_USB_PORT_NUM];

static char title_text[UI_USB_PORT_NUM][5];
static char info_text[UI_USB_PORT_NUM][48];
static char state_text[UI_USB_PORT_NUM][8];

static lv_style_t style_card;
static lv_style_t style_card_on;
static lv_style_t style_card_off;
static lv_style_t style_card_warn;
static lv_style_t style_title;
static lv_style_t style_value;
static lv_style_t style_muted;
static uint8_t styles_ready = 0;
static uint8_t pending_port = 0;
static uint8_t refresh_busy = 0;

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

    lv_obj_set_size(sw, 42, 22);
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

static void open_detail_async(void *user_data)
{
    lv_obj_t *scr = (lv_obj_t *)user_data;

    ui_usb_list_release();
    lv_obj_clean(scr);
    lv_obj_clear_flag(scr, LV_OBJ_FLAG_SCROLLABLE);
    ui_manager_apply_screen_bg(scr);
    ui_usb_detail_show(scr, pending_port);
}

static void usb_styles_init(void)
{
    if(styles_ready)
    {
        return;
    }

    lv_style_init(&style_card);
    lv_style_set_radius(&style_card, 12);
    lv_style_set_bg_opa(&style_card, LV_OPA_COVER);
    lv_style_set_border_width(&style_card, 1);
    lv_style_set_border_color(&style_card, lv_color_hex(UI_COLOR_BORDER));
    lv_style_set_pad_all(&style_card, 8);
    lv_style_set_shadow_width(&style_card, 10);
    lv_style_set_shadow_color(&style_card, lv_color_hex(0x020406));
    lv_style_set_shadow_opa(&style_card, LV_OPA_20);
    lv_style_set_shadow_ofs_y(&style_card, 4);

    lv_style_init(&style_card_on);
    lv_style_set_bg_color(&style_card_on, lv_color_hex(UI_COLOR_SURFACE_OK));
    lv_style_set_bg_grad_color(&style_card_on, lv_color_hex(0x1C3A30));
    lv_style_set_bg_grad_dir(&style_card_on, LV_GRAD_DIR_VER);
    lv_style_set_border_color(&style_card_on, lv_color_hex(UI_COLOR_SUCCESS));

    lv_style_init(&style_card_off);
    lv_style_set_bg_color(&style_card_off, lv_color_hex(UI_COLOR_SURFACE_IDLE));
    lv_style_set_bg_grad_color(&style_card_off, lv_color_hex(UI_COLOR_SURFACE_2));
    lv_style_set_bg_grad_dir(&style_card_off, LV_GRAD_DIR_VER);
    lv_style_set_border_color(&style_card_off, lv_color_hex(UI_COLOR_BORDER));

    lv_style_init(&style_card_warn);
    lv_style_set_bg_color(&style_card_warn, lv_color_hex(UI_COLOR_SURFACE_WARN));
    lv_style_set_bg_grad_color(&style_card_warn, lv_color_hex(0x41242C));
    lv_style_set_bg_grad_dir(&style_card_warn, LV_GRAD_DIR_VER);
    lv_style_set_border_color(&style_card_warn, lv_color_hex(UI_COLOR_DANGER));

    lv_style_init(&style_title);
    lv_style_set_text_color(&style_title, lv_color_hex(UI_COLOR_TEXT));
    lv_style_set_text_font(&style_title, &lv_font_montserrat_14);

    lv_style_init(&style_value);
    lv_style_set_text_color(&style_value, lv_color_hex(UI_COLOR_TEXT));
    lv_style_set_text_font(&style_value, &lv_font_montserrat_12);

    lv_style_init(&style_muted);
    lv_style_set_text_color(&style_muted, lv_color_hex(UI_COLOR_TEXT_MUTED));
    lv_style_set_text_font(&style_muted, &lv_font_montserrat_12);

    styles_ready = 1;
}

static void back_cb(lv_event_t *e)
{
    if(lv_event_get_code(e) == LV_EVENT_CLICKED)
    {
        ui_manager_goto_home();
    }
}

static void usb_btn_event_cb(lv_event_t *e)
{
    if(lv_event_get_code(e) == LV_EVENT_CLICKED)
    {
        if(lv_event_get_target(e) != lv_event_get_current_target(e))
        {
            return;
        }

        lv_obj_t *btn = lv_event_get_target(e);
        pending_port = (uint8_t)(uintptr_t)lv_obj_get_user_data(btn);
        lv_async_call(open_detail_async, lv_scr_act());
    }
}

static void usb_switch_event_cb(lv_event_t *e)
{
    lv_obj_t *sw;
    uint8_t port;
    uint8_t enabled;

    if(refresh_busy || lv_event_get_code(e) != LV_EVENT_VALUE_CHANGED)
    {
        return;
    }

    sw = lv_event_get_current_target(e);
    port = (uint8_t)(uintptr_t)lv_obj_get_user_data(sw);
    if(!usb_output_available(port))
    {
        ui_usb_list_refresh();
        return;
    }

    enabled = lv_obj_has_state(sw, LV_STATE_CHECKED) ? 1U : 0U;
    ui_model_usb_set_enabled(port, enabled);
    USBPower_SetEnabled(port, enabled);
    ui_usb_list_refresh();
}

static void apply_card_style(uint8_t i, const ui_usb_data_t *d)
{
    lv_obj_remove_style(btn_usb[i], &style_card_on, LV_PART_MAIN);
    lv_obj_remove_style(btn_usb[i], &style_card_off, LV_PART_MAIN);
    lv_obj_remove_style(btn_usb[i], &style_card_warn, LV_PART_MAIN);

    if(d->overload)
    {
        lv_obj_add_style(btn_usb[i], &style_card_warn, LV_PART_MAIN);
        lv_snprintf(state_text[i], sizeof(state_text[i]), "TRIP");
        lv_label_set_text_static(lb_state[i], state_text[i]);
        lv_obj_set_style_text_color(lb_state[i], lv_color_hex(UI_COLOR_DANGER), 0);
    }
    else if(!d->monitored)
    {
        if(d->enabled)
        {
            lv_obj_add_style(btn_usb[i], &style_card_on, LV_PART_MAIN);
            lv_snprintf(state_text[i], sizeof(state_text[i]), "MAN ON");
            lv_label_set_text_static(lb_state[i], state_text[i]);
            lv_obj_set_style_text_color(lb_state[i], lv_color_hex(UI_COLOR_SUCCESS), 0);
        }
        else
        {
            lv_obj_add_style(btn_usb[i], &style_card_off, LV_PART_MAIN);
            lv_snprintf(state_text[i], sizeof(state_text[i]), "MAN OFF");
            lv_label_set_text_static(lb_state[i], state_text[i]);
            lv_obj_set_style_text_color(lb_state[i], lv_color_hex(UI_COLOR_TEXT_MUTED), 0);
        }
    }
    else if(!d->online)
    {
        lv_obj_add_style(btn_usb[i], &style_card_off, LV_PART_MAIN);
        lv_snprintf(state_text[i], sizeof(state_text[i]), "NO INA");
        lv_label_set_text_static(lb_state[i], state_text[i]);
        lv_obj_set_style_text_color(lb_state[i], lv_color_hex(UI_COLOR_WARNING), 0);
    }
    else if(d->enabled)
    {
        lv_obj_add_style(btn_usb[i], &style_card_on, LV_PART_MAIN);
        lv_snprintf(state_text[i], sizeof(state_text[i]), "ON");
        lv_label_set_text_static(lb_state[i], state_text[i]);
        lv_obj_set_style_text_color(lb_state[i], lv_color_hex(UI_COLOR_SUCCESS), 0);
    }
    else
    {
        lv_obj_add_style(btn_usb[i], &style_card_off, LV_PART_MAIN);
        lv_snprintf(state_text[i], sizeof(state_text[i]), "OFF");
        lv_label_set_text_static(lb_state[i], state_text[i]);
        lv_obj_set_style_text_color(lb_state[i], lv_color_hex(UI_COLOR_TEXT_MUTED), 0);
    }
}

void ui_usb_list_create(lv_obj_t *parent)
{
    uint8_t i;

    usb_styles_init();

    usb_root = lv_obj_create(parent);
    lv_obj_remove_style_all(usb_root);
    lv_obj_set_size(usb_root, lv_pct(100), lv_pct(100));
    lv_obj_clear_flag(usb_root, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_opa(usb_root, LV_OPA_TRANSP, 0);

    lv_obj_t *title = lv_label_create(usb_root);
    lv_label_set_text(title, "USB Hub");
    lv_obj_set_style_text_color(title, lv_color_hex(UI_COLOR_TEXT), 0);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_16, 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 8);

    lv_obj_t *back = lv_btn_create(usb_root);
    lv_obj_set_size(back, 58, 28);
    lv_obj_align(back, LV_ALIGN_TOP_LEFT, 8, 6);
    ui_manager_style_button(back, 14);
    lv_obj_add_event_cb(back, back_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_t *back_label = lv_label_create(back);
    lv_label_set_text(back_label, "Back");
    lv_obj_set_style_text_color(back_label, lv_color_hex(UI_COLOR_TEXT), 0);
    lv_obj_center(back_label);

    for(i = 0; i < UI_USB_PORT_NUM; i++)
    {
        uint8_t col = i % 2;
        uint8_t row = i / 2;
        int16_t x = USB_CARD_X0 + col * (USB_CARD_W + USB_CARD_GAP_X);
        int16_t y = USB_CARD_Y0 + row * (USB_CARD_H + USB_CARD_GAP_Y);

        btn_usb[i] = lv_btn_create(usb_root);
        lv_obj_set_size(btn_usb[i], USB_CARD_W, USB_CARD_H);
        lv_obj_align(btn_usb[i], LV_ALIGN_TOP_LEFT, x, y);
        lv_obj_add_style(btn_usb[i], &style_card, LV_PART_MAIN);
        lv_obj_set_user_data(btn_usb[i], (void *)(uintptr_t)i);
        lv_obj_add_event_cb(btn_usb[i], usb_btn_event_cb, LV_EVENT_CLICKED, NULL);
        lv_obj_clear_flag(btn_usb[i], LV_OBJ_FLAG_SCROLLABLE);

        lv_snprintf(title_text[i], sizeof(title_text[i]), "USB%d", i + 1);
        lb_title[i] = lv_label_create(btn_usb[i]);
        lv_label_set_text_static(lb_title[i], title_text[i]);
        lv_obj_add_style(lb_title[i], &style_title, 0);
        lv_obj_align(lb_title[i], LV_ALIGN_TOP_LEFT, 0, 0);

        sw_usb[i] = lv_switch_create(btn_usb[i]);
        lv_obj_set_user_data(sw_usb[i], (void *)(uintptr_t)i);
        lv_obj_align(sw_usb[i], LV_ALIGN_TOP_RIGHT, 0, 0);
        lv_obj_clear_flag(sw_usb[i], LV_OBJ_FLAG_EVENT_BUBBLE);
        lv_obj_add_event_cb(sw_usb[i], usb_switch_event_cb, LV_EVENT_VALUE_CHANGED, NULL);
        style_usb_switch(sw_usb[i]);

        lb_state[i] = lv_label_create(btn_usb[i]);
        lv_obj_add_style(lb_state[i], &style_muted, 0);
        lv_obj_align(lb_state[i], LV_ALIGN_TOP_LEFT, 0, 22);

        lb_info[i] = lv_label_create(btn_usb[i]);
        lv_obj_add_style(lb_info[i], &style_value, 0);
        lv_label_set_long_mode(lb_info[i], LV_LABEL_LONG_CLIP);
        lv_obj_set_width(lb_info[i], USB_CARD_W - 14);
        lv_obj_align(lb_info[i], LV_ALIGN_TOP_LEFT, 0, 44);
    }

    ui_usb_list_refresh();
}

void ui_usb_list_refresh(void)
{
    uint8_t i;

    if(usb_root == NULL)
    {
        return;
    }

    if(refresh_busy)
    {
        return;
    }
    refresh_busy = 1;

    for(i = 0; i < UI_USB_PORT_NUM; i++)
    {
        const ui_usb_data_t *d = ui_model_get_usb(i);
        if(d == NULL || btn_usb[i] == NULL)
        {
            continue;
        }

        apply_card_style(i, d);
        if(sw_usb[i] != NULL)
        {
            if(d->enabled)
            {
                lv_obj_add_state(sw_usb[i], LV_STATE_CHECKED);
            }
            else
            {
                lv_obj_clear_state(sw_usb[i], LV_STATE_CHECKED);
            }

            if(usb_output_available(i))
            {
                lv_obj_clear_state(sw_usb[i], LV_STATE_DISABLED);
            }
            else
            {
                lv_obj_add_state(sw_usb[i], LV_STATE_DISABLED);
            }
        }

        if(d->monitored && d->online)
        {
            lv_snprintf(info_text[i],
                        sizeof(info_text[i]),
                        "%d.%02dV  %d.%02dA\n%d.%02dW  L%d.%02dA",
                        d->mv / 1000,
                        (d->mv % 1000) / 10,
                        d->ma / 1000,
                        (d->ma % 1000) / 10,
                        d->mw / 1000,
                        (d->mw % 1000) / 10,
                        d->limit_ma / 1000,
                        (d->limit_ma % 1000) / 10);
        }
        else
        {
            lv_snprintf(info_text[i],
                        sizeof(info_text[i]),
                        "--.--V  --.--A\n--.--W  L%d.%02dA",
                        d->limit_ma / 1000,
                        (d->limit_ma % 1000) / 10);
        }

        lv_label_set_text_static(lb_info[i], info_text[i]);
    }

    refresh_busy = 0;
}

void ui_usb_list_release(void)
{
    uint8_t i;

    refresh_busy = 0;
    usb_root = NULL;
    for(i = 0; i < UI_USB_PORT_NUM; i++)
    {
        btn_usb[i] = NULL;
        lb_title[i] = NULL;
        lb_info[i] = NULL;
        lb_state[i] = NULL;
        sw_usb[i] = NULL;
    }
}
