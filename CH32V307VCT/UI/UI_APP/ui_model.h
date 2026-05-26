#ifndef __UI_MODEL_H
#define __UI_MODEL_H

#include <stdint.h>

#define UI_USB_PORT_NUM 4

typedef struct
{
    uint16_t mv;
    uint16_t ma;
    uint16_t mw;
    uint16_t limit_ma;
    uint8_t enabled;
    uint8_t overload;
    uint8_t online;
    uint8_t monitored;
} ui_usb_data_t;

typedef struct
{
    const char *weather;
    const char *sensor;
    int16_t temp_x10;
    uint16_t hum_x10;
    uint8_t sensor_online;
    const char *net;
} ui_weather_data_t;

typedef struct
{
    uint16_t remain_sec;
    uint16_t duration_sec;
    uint8_t running;
    uint8_t active;
} ui_pomodoro_data_t;

void ui_model_init(void);
void ui_model_task_1s(void);

const ui_usb_data_t *ui_model_get_usb(uint8_t port);
const ui_weather_data_t *ui_model_get_weather(void);
const ui_pomodoro_data_t *ui_model_get_pomodoro(void);

void ui_model_usb_toggle(uint8_t port);
void ui_model_usb_set_enabled(uint8_t port, uint8_t enabled);
void ui_model_usb_set_measurement(uint8_t port,
                                  uint16_t mv,
                                  uint16_t ma,
                                  uint16_t mw);
void ui_model_usb_set_monitored(uint8_t port, uint8_t monitored);
void ui_model_usb_set_online(uint8_t port, uint8_t online);
void ui_model_usb_set_overload(uint8_t port, uint8_t overload);
void ui_model_usb_trip_overload(uint8_t port);
void ui_model_usb_set_limit_ma(uint8_t port, uint16_t limit_ma);
void ui_model_weather_set_sensor(uint8_t online,
                                 int16_t temp_x10,
                                 uint16_t hum_x10);
void ui_model_pomodoro_set_duration_min(uint8_t minutes);
void ui_model_pomodoro_adjust_duration(int8_t step_min);
void ui_model_pomodoro_start_pause(void);
void ui_model_pomodoro_stop(void);

#endif
