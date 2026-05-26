#include "ui_pomodoro.h"
#include "ui_manager.h"
#include "ui_model.h"

#include "lvgl.h"
#include <stdint.h>

#define POMO_MIN_MINUTES 5
#define POMO_MAX_MINUTES 60
#define POMO_STEP_MINUTES 5
#define POMO_ARC_MAX_INDEX 12

static lv_obj_t *arc_timer;
static lv_obj_t *label_time;
static lv_obj_t *label_state;
static lv_obj_t *label_hint;
static lv_obj_t *label_start;
static lv_obj_t *btn_minus;
static lv_obj_t *btn_plus;
static lv_obj_t *btn_start;
static lv_obj_t *btn_stop;

static char time_text[16];

static uint8_t refreshing = 0;
static uint8_t interactive_locked = 0;
static volatile uint8_t action_pending = 0;
static uint16_t last_remain_sec = 0xFFFF;
static uint16_t last_duration_sec = 0xFFFF;
static uint8_t last_running = 0xFF;
static uint8_t last_active = 0xFF;

typedef enum
{
    POMO_ACTION_NONE = 0,
    POMO_ACTION_BACK,
    POMO_ACTION_ADJUST_MINUS,
    POMO_ACTION_ADJUST_PLUS,
    POMO_ACTION_START_PAUSE,
    POMO_ACTION_STOP
} pomo_action_t;

static void apply_interactive_state(uint8_t active);
static void invalidate_refresh_cache(void);
static uint8_t ui_ready(void);
static void queue_action(pomo_action_t action);

static void back_cb(lv_event_t *e)
{
    if(lv_event_get_code(e) == LV_EVENT_CLICKED)
    {
        queue_action(POMO_ACTION_BACK);
    }
}

static uint8_t duration_to_index(uint16_t duration_sec)
{
    uint8_t minutes = (uint8_t)(duration_sec / 60);

    if(minutes < POMO_MIN_MINUTES)
    {
        minutes = POMO_MIN_MINUTES;
    }
    else if(minutes > POMO_MAX_MINUTES)
    {
        minutes = POMO_MAX_MINUTES;
    }

    return (uint8_t)(minutes / POMO_STEP_MINUTES);
}

static void adjust_cb(lv_event_t *e)
{
    if(lv_event_get_code(e) == LV_EVENT_CLICKED)
    {
        if(interactive_locked)
        {
            return;
        }

        int8_t step = (int8_t)(intptr_t)lv_event_get_user_data(e);

        if(step > 0)
        {
            queue_action(POMO_ACTION_ADJUST_PLUS);
        }
        else
        {
            queue_action(POMO_ACTION_ADJUST_MINUS);
        }
    }
}

static void start_pause_cb(lv_event_t *e)
{
    if(lv_event_get_code(e) == LV_EVENT_CLICKED)
    {
        queue_action(POMO_ACTION_START_PAUSE);
    }
}

static void stop_cb(lv_event_t *e)
{
    if(lv_event_get_code(e) == LV_EVENT_CLICKED)
    {
        if(!interactive_locked)
        {
            return;
        }

        queue_action(POMO_ACTION_STOP);
    }
}

static void apply_interactive_state(uint8_t active)
{
    if(btn_minus == NULL || btn_plus == NULL || btn_start == NULL || btn_stop == NULL)
    {
        return;
    }

    if(active)
    {
        lv_obj_clear_flag(btn_minus, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_clear_flag(btn_plus, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_flag(btn_stop, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_set_style_bg_color(btn_start, lv_color_hex(UI_COLOR_WARNING), 0);
        lv_obj_set_style_bg_grad_color(btn_start, lv_color_hex(0xD7943F), 0);
        lv_obj_set_style_bg_color(btn_stop, lv_color_hex(UI_COLOR_SURFACE_WARN), 0);
        lv_obj_set_style_bg_grad_color(btn_stop, lv_color_hex(0x44262F), 0);
        lv_obj_set_style_border_color(btn_stop, lv_color_hex(UI_COLOR_DANGER), 0);
        lv_obj_set_style_bg_opa(btn_minus, LV_OPA_30, 0);
        lv_obj_set_style_bg_opa(btn_plus, LV_OPA_30, 0);
        lv_obj_set_style_bg_opa(btn_stop, LV_OPA_COVER, 0);
        lv_obj_set_style_text_opa(btn_minus, LV_OPA_50, 0);
        lv_obj_set_style_text_opa(btn_plus, LV_OPA_50, 0);
        lv_obj_set_style_text_opa(btn_stop, LV_OPA_COVER, 0);
    }
    else
    {
        lv_obj_add_flag(btn_minus, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_flag(btn_plus, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_clear_flag(btn_stop, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_set_style_bg_color(btn_start, lv_color_hex(UI_COLOR_SUCCESS), 0);
        lv_obj_set_style_bg_grad_color(btn_start, lv_color_hex(0x1FA881), 0);
        lv_obj_set_style_bg_color(btn_stop, lv_color_hex(UI_COLOR_SURFACE_2), 0);
        lv_obj_set_style_bg_grad_color(btn_stop, lv_color_hex(UI_COLOR_SURFACE_3), 0);
        lv_obj_set_style_border_color(btn_stop, lv_color_hex(UI_COLOR_BORDER), 0);
        lv_obj_set_style_bg_opa(btn_minus, LV_OPA_COVER, 0);
        lv_obj_set_style_bg_opa(btn_plus, LV_OPA_COVER, 0);
        lv_obj_set_style_bg_opa(btn_stop, LV_OPA_30, 0);
        lv_obj_set_style_text_opa(btn_minus, LV_OPA_COVER, 0);
        lv_obj_set_style_text_opa(btn_plus, LV_OPA_COVER, 0);
        lv_obj_set_style_text_opa(btn_stop, LV_OPA_50, 0);
    }

    interactive_locked = active ? 1U : 0U;
}

static void invalidate_refresh_cache(void)
{
    last_remain_sec = 0xFFFF;
    last_duration_sec = 0xFFFF;
    last_running = 0xFF;
    last_active = 0xFF;
}

static uint8_t ui_ready(void)
{
    if(arc_timer == NULL || label_time == NULL || label_state == NULL)
    {
        return 0;
    }

    if(label_hint == NULL || label_start == NULL || btn_minus == NULL)
    {
        return 0;
    }

    if(btn_plus == NULL || btn_start == NULL || btn_stop == NULL)
    {
        return 0;
    }

    return 1;
}

static void run_action(pomo_action_t action)
{
    const ui_pomodoro_data_t *d = ui_model_get_pomodoro();

    switch(action)
    {
        case POMO_ACTION_BACK:
            ui_manager_goto_home();
            return;

        case POMO_ACTION_ADJUST_MINUS:
            if(!d->active)
            {
                ui_model_pomodoro_adjust_duration(-POMO_STEP_MINUTES);
            }
            break;

        case POMO_ACTION_ADJUST_PLUS:
            if(!d->active)
            {
                ui_model_pomodoro_adjust_duration(POMO_STEP_MINUTES);
            }
            break;

        case POMO_ACTION_START_PAUSE:
            ui_model_pomodoro_start_pause();
            break;

        case POMO_ACTION_STOP:
            ui_model_pomodoro_stop();
            break;

        default:
            return;
    }

    invalidate_refresh_cache();
    ui_pomodoro_refresh();
}

static void queue_action(pomo_action_t action)
{
    if(action_pending)
    {
        return;
    }

    action_pending = (uint8_t)action;
}

static lv_obj_t *create_round_btn(lv_obj_t *parent,
                                  const char *txt,
                                  lv_coord_t size,
                                  lv_color_t bg,
                                  lv_event_cb_t cb,
                                  void *user_data)
{
    lv_obj_t *btn = lv_btn_create(parent);
    lv_obj_set_size(btn, size, size);
    ui_manager_style_button(btn, LV_RADIUS_CIRCLE);
    lv_obj_set_style_bg_color(btn, bg, 0);
    lv_obj_set_style_bg_grad_color(btn, lv_color_hex(UI_COLOR_SURFACE_3), 0);
    lv_obj_add_event_cb(btn, cb, LV_EVENT_CLICKED, user_data);

    lv_obj_t *label = lv_label_create(btn);
    lv_label_set_text(label, txt);
    lv_obj_set_style_text_color(label, lv_color_hex(UI_COLOR_TEXT), 0);
    lv_obj_set_style_text_font(label, &lv_font_montserrat_16, 0);
    lv_obj_center(label);

    return btn;
}

static void set_time_label(uint16_t min, uint16_t sec, uint8_t show_seconds)
{
    if(show_seconds)
    {
        lv_snprintf(time_text,
                    sizeof(time_text),
                    "%02u:%02u",
                    (unsigned int)min,
                    (unsigned int)sec);
    }
    else
    {
        lv_snprintf(time_text,
                    sizeof(time_text),
                    "%u min",
                    (unsigned int)min);
    }

    lv_label_set_text(label_time, time_text);
}

static lv_obj_t *create_pill_btn(lv_obj_t *parent,
                                 const char *txt,
                                 lv_coord_t w,
                                 lv_coord_t h,
                                 lv_color_t bg,
                                 lv_event_cb_t cb)
{
    lv_obj_t *btn = lv_btn_create(parent);
    lv_obj_set_size(btn, w, h);
    ui_manager_style_button(btn, 10);
    lv_obj_set_style_bg_color(btn, bg, 0);
    lv_obj_add_event_cb(btn, cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *label = lv_label_create(btn);
    lv_label_set_text(label, txt);
    lv_obj_set_style_text_color(label, lv_color_hex(UI_COLOR_TEXT), 0);
    lv_obj_set_style_text_font(label, &lv_font_montserrat_14, 0);
    lv_obj_center(label);

    return btn;
}

void ui_pomodoro_create(void)
{
    lv_obj_t *scr = lv_scr_act();

    refreshing = 0;
    interactive_locked = 0;
    action_pending = 0;
    invalidate_refresh_cache();

    ui_manager_apply_screen_bg(scr);

    lv_obj_t *title = lv_label_create(scr);
    lv_label_set_text(title, "Pomodoro");
    lv_obj_set_style_text_color(title, lv_color_hex(UI_COLOR_TEXT), 0);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_16, 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 8);

    lv_obj_t *back = lv_btn_create(scr);
    lv_obj_set_size(back, 42, 28);
    lv_obj_align(back, LV_ALIGN_TOP_LEFT, 8, 6);
    ui_manager_style_button(back, 14);
    lv_obj_add_event_cb(back, back_cb, LV_EVENT_CLICKED, 0);

    lv_obj_t *back_label = lv_label_create(back);
    lv_label_set_text(back_label, LV_SYMBOL_LEFT);
    lv_obj_set_style_text_color(back_label, lv_color_hex(UI_COLOR_TEXT), 0);
    lv_obj_set_style_text_font(back_label, &lv_font_montserrat_16, 0);
    lv_obj_center(back_label);

    label_state = lv_label_create(scr);
    lv_label_set_text(label_state, "READY");
    lv_obj_set_style_text_color(label_state, lv_color_hex(UI_COLOR_SUCCESS), 0);
    lv_obj_set_style_text_font(label_state, &lv_font_montserrat_12, 0);
    lv_obj_align(label_state, LV_ALIGN_TOP_RIGHT, -12, 14);

    arc_timer = lv_arc_create(scr);
    lv_obj_set_size(arc_timer, 148, 148);
    lv_obj_align(arc_timer, LV_ALIGN_TOP_MID, 0, 40);
    lv_arc_set_bg_angles(arc_timer, 135, 45);
    lv_arc_set_rotation(arc_timer, 0);
    lv_arc_set_range(arc_timer, 0, POMO_ARC_MAX_INDEX);
    lv_arc_set_change_rate(arc_timer, 1800);
    lv_obj_set_style_arc_width(arc_timer, 12, LV_PART_MAIN);
    lv_obj_set_style_arc_width(arc_timer, 12, LV_PART_INDICATOR);
    lv_obj_set_style_arc_color(arc_timer, lv_color_hex(UI_COLOR_SURFACE_3), LV_PART_MAIN);
    lv_obj_set_style_arc_color(arc_timer, lv_color_hex(UI_COLOR_ACCENT), LV_PART_INDICATOR);
    lv_obj_set_style_arc_rounded(arc_timer, true, LV_PART_MAIN);
    lv_obj_set_style_arc_rounded(arc_timer, true, LV_PART_INDICATOR);
    lv_obj_set_style_bg_color(arc_timer, lv_color_hex(UI_COLOR_TEXT), LV_PART_KNOB);
    lv_obj_set_style_border_width(arc_timer, 2, LV_PART_KNOB);
    lv_obj_set_style_border_color(arc_timer, lv_color_hex(UI_COLOR_ACCENT), LV_PART_KNOB);
    lv_obj_set_style_shadow_width(arc_timer, 6, LV_PART_KNOB);
    lv_obj_set_style_shadow_color(arc_timer, lv_color_hex(UI_COLOR_ACCENT), LV_PART_KNOB);
    lv_obj_set_style_shadow_opa(arc_timer, LV_OPA_50, LV_PART_KNOB);
    lv_obj_set_style_bg_opa(arc_timer, LV_OPA_TRANSP, 0);
    lv_obj_clear_flag(arc_timer, LV_OBJ_FLAG_CLICKABLE);

    label_time = lv_label_create(scr);
    time_text[0] = '2';
    time_text[1] = '5';
    time_text[2] = ':';
    time_text[3] = '0';
    time_text[4] = '0';
    time_text[5] = '\0';
    lv_label_set_text(label_time, time_text);
    lv_obj_set_style_text_color(label_time, lv_color_hex(UI_COLOR_TEXT), 0);
    lv_obj_set_style_text_font(label_time, &lv_font_montserrat_20, 0);
    lv_obj_align_to(label_time, arc_timer, LV_ALIGN_CENTER, 0, -8);

    label_hint = lv_label_create(scr);
    lv_label_set_text_static(label_hint, "Tap +/- to choose time");
    lv_obj_set_style_text_color(label_hint, lv_color_hex(UI_COLOR_TEXT_MUTED), 0);
    lv_obj_set_style_text_font(label_hint, &lv_font_montserrat_12, 0);
    lv_obj_align_to(label_hint, arc_timer, LV_ALIGN_CENTER, 0, 25);

    btn_minus = create_round_btn(scr,
                                 LV_SYMBOL_MINUS,
                                 38,
                                 lv_color_hex(UI_COLOR_SURFACE_2),
                                 adjust_cb,
                                 (void *)(intptr_t)-POMO_STEP_MINUTES);
    lv_obj_align(btn_minus, LV_ALIGN_BOTTOM_MID, -112, -8);

    btn_start = create_pill_btn(scr,
                                LV_SYMBOL_PLAY " Start",
                                100,
                                38,
                                lv_color_hex(UI_COLOR_SUCCESS),
                                start_pause_cb);
    lv_obj_align(btn_start, LV_ALIGN_BOTTOM_MID, -30, -8);
    label_start = lv_obj_get_child(btn_start, 0);

    btn_stop = create_pill_btn(scr,
                               LV_SYMBOL_STOP " Stop",
                               76,
                               38,
                               lv_color_hex(UI_COLOR_SURFACE_2),
                               stop_cb);
    lv_obj_align(btn_stop, LV_ALIGN_BOTTOM_MID, 62, -8);

    btn_plus = create_round_btn(scr,
                                LV_SYMBOL_PLUS,
                                38,
                                lv_color_hex(UI_COLOR_SURFACE_2),
                                adjust_cb,
                                (void *)(intptr_t)POMO_STEP_MINUTES);
    lv_obj_align(btn_plus, LV_ALIGN_BOTTOM_MID, 126, -8);

    lv_obj_move_to_index(back, -1);
    lv_obj_move_to_index(btn_minus, -1);
    lv_obj_move_to_index(btn_start, -1);
    lv_obj_move_to_index(btn_stop, -1);
    lv_obj_move_to_index(btn_plus, -1);

    ui_pomodoro_refresh();
}

void ui_pomodoro_refresh(void)
{
    const ui_pomodoro_data_t *d = ui_model_get_pomodoro();
    uint16_t min;
    uint16_t sec;
    uint8_t duration_min;
    uint8_t arc_index;
    int16_t arc_value;

    if(!ui_ready() || refreshing)
    {
        return;
    }

    if(d->remain_sec == last_remain_sec &&
       d->duration_sec == last_duration_sec &&
       d->running == last_running &&
       d->active == last_active)
    {
        return;
    }

    min = d->remain_sec / 60;
    sec = d->remain_sec % 60;
    duration_min = (uint8_t)(d->duration_sec / 60);

    refreshing = 1;

    if(d->active)
    {
        if(d->duration_sec == 0)
        {
            arc_value = 0;
        }
        else
        {
            arc_value = (int16_t)(((uint32_t)d->remain_sec * 100U) / d->duration_sec);
        }

        lv_arc_set_range(arc_timer, 0, 100);
        lv_arc_set_value(arc_timer, arc_value);
        lv_obj_set_style_arc_color(arc_timer, lv_color_hex(UI_COLOR_ACCENT), LV_PART_INDICATOR);
        lv_obj_set_style_bg_opa(arc_timer, LV_OPA_TRANSP, LV_PART_KNOB);
        lv_obj_set_style_border_opa(arc_timer, LV_OPA_TRANSP, LV_PART_KNOB);
        lv_obj_set_style_shadow_opa(arc_timer, LV_OPA_TRANSP, LV_PART_KNOB);

        if(!interactive_locked || action_pending == 0)
        {
            apply_interactive_state(1);
        }

        set_time_label(min, sec, 1);

        if(d->running)
        {
            lv_label_set_text_static(label_state, "FOCUS");
            lv_label_set_text_static(label_hint, "Stop to change duration");
            lv_label_set_text_static(label_start, LV_SYMBOL_PAUSE " Pause");
            lv_obj_set_style_text_color(label_state, lv_color_hex(UI_COLOR_SUCCESS), 0);
        }
        else
        {
            lv_label_set_text_static(label_state, "PAUSED");
            lv_label_set_text_static(label_hint, "Stop to change duration");
            lv_label_set_text_static(label_start, LV_SYMBOL_PLAY " Resume");
            lv_obj_set_style_text_color(label_state, lv_color_hex(UI_COLOR_TEXT_MUTED), 0);
        }
    }
    else
    {
        arc_index = duration_to_index(d->duration_sec);

        lv_arc_set_range(arc_timer, 0, POMO_ARC_MAX_INDEX);
        lv_arc_set_value(arc_timer, arc_index);
        lv_obj_set_style_arc_color(arc_timer, lv_color_hex(UI_COLOR_ACCENT), LV_PART_INDICATOR);
        lv_obj_set_style_bg_opa(arc_timer, LV_OPA_COVER, LV_PART_KNOB);
        lv_obj_set_style_border_opa(arc_timer, LV_OPA_COVER, LV_PART_KNOB);
        lv_obj_set_style_shadow_opa(arc_timer, LV_OPA_50, LV_PART_KNOB);

        if(interactive_locked || action_pending == 0)
        {
            apply_interactive_state(0);
        }

        set_time_label(duration_min, 0, 0);
        lv_label_set_text_static(label_state, "READY");
        lv_label_set_text_static(label_hint, "Tap +/- to choose time");
        lv_label_set_text_static(label_start, LV_SYMBOL_PLAY " Start");
        lv_obj_set_style_text_color(label_state, lv_color_hex(UI_COLOR_SUCCESS), 0);
    }

    last_remain_sec = d->remain_sec;
    last_duration_sec = d->duration_sec;
    last_running = d->running;
    last_active = d->active;
    refreshing = 0;
}

void ui_pomodoro_process_pending(void)
{
    uint8_t action;

    if(refreshing)
    {
        return;
    }

    action = action_pending;
    if(action == POMO_ACTION_NONE)
    {
        return;
    }

    action_pending = POMO_ACTION_NONE;
    run_action((pomo_action_t)action);
}

void ui_pomodoro_release(void)
{
    arc_timer = NULL;
    label_time = NULL;
    label_state = NULL;
    label_hint = NULL;
    label_start = NULL;
    btn_minus = NULL;
    btn_plus = NULL;
    btn_start = NULL;
    btn_stop = NULL;
    refreshing = 0;
    interactive_locked = 0;
    action_pending = POMO_ACTION_NONE;
    invalidate_refresh_cache();
}
