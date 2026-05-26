#include "ui_model.h"

static ui_usb_data_t usb_data[UI_USB_PORT_NUM];
static ui_weather_data_t weather_data;
static ui_pomodoro_data_t pomodoro_data;

#define POMODORO_MIN_MINUTES 5
#define POMODORO_MAX_MINUTES 60
#define POMODORO_STEP_MINUTES 5
#define POMODORO_DEFAULT_MINUTES 25

void ui_model_init(void)
{
    uint8_t i;

    for(i = 0; i < UI_USB_PORT_NUM; i++)
    {
        usb_data[i] = (ui_usb_data_t){0, 0, 0, 2000, 1, 0, 0, 0};
    }

    weather_data.weather = "Indoor";
    weather_data.sensor = "AHT20";
    weather_data.temp_x10 = 0;
    weather_data.hum_x10 = 0;
    weather_data.sensor_online = 0;
    weather_data.net = "Sensor standby";

    pomodoro_data.duration_sec = POMODORO_DEFAULT_MINUTES * 60;
    pomodoro_data.remain_sec = pomodoro_data.duration_sec;
    pomodoro_data.running = 0;
    pomodoro_data.active = 0;
}

void ui_model_task_1s(void)
{
    if(pomodoro_data.running && pomodoro_data.remain_sec > 0)
    {
        pomodoro_data.remain_sec--;
    }

    if(pomodoro_data.active && pomodoro_data.remain_sec == 0)
    {
        ui_model_pomodoro_stop();
    }
}

const ui_usb_data_t *ui_model_get_usb(uint8_t port)
{
    if(port >= UI_USB_PORT_NUM)
    {
        return 0;
    }

    return &usb_data[port];
}

const ui_weather_data_t *ui_model_get_weather(void)
{
    return &weather_data;
}

const ui_pomodoro_data_t *ui_model_get_pomodoro(void)
{
    return &pomodoro_data;
}

void ui_model_usb_toggle(uint8_t port)
{
    if(port >= UI_USB_PORT_NUM)
    {
        return;
    }

    ui_model_usb_set_enabled(port, (uint8_t)!usb_data[port].enabled);
}

void ui_model_usb_set_enabled(uint8_t port, uint8_t enabled)
{
    if(port >= UI_USB_PORT_NUM)
    {
        return;
    }

    usb_data[port].enabled = enabled ? 1 : 0;
    if(enabled)
    {
        usb_data[port].overload = 0;
    }
}

void ui_model_usb_set_measurement(uint8_t port,
                                  uint16_t mv,
                                  uint16_t ma,
                                  uint16_t mw)
{
    if(port >= UI_USB_PORT_NUM)
    {
        return;
    }

    usb_data[port].mv = mv;
    usb_data[port].ma = ma;
    usb_data[port].mw = mw;
    usb_data[port].online = 1;

    if(usb_data[port].overload)
    {
        return;
    }

    if(usb_data[port].enabled)
    {
        usb_data[port].overload = (ma > usb_data[port].limit_ma) ? 1 : 0;
    }
}

void ui_model_usb_set_monitored(uint8_t port, uint8_t monitored)
{
    if(port >= UI_USB_PORT_NUM)
    {
        return;
    }

    usb_data[port].monitored = monitored ? 1 : 0;
    if(!monitored)
    {
        usb_data[port].overload = 0;
        ui_model_usb_set_online(port, 0);
    }
}

void ui_model_usb_set_online(uint8_t port, uint8_t online)
{
    if(port >= UI_USB_PORT_NUM)
    {
        return;
    }

    usb_data[port].online = online ? 1 : 0;
    if(!online)
    {
        usb_data[port].mv = 0;
        usb_data[port].ma = 0;
        usb_data[port].mw = 0;
    }
}

void ui_model_usb_set_overload(uint8_t port, uint8_t overload)
{
    if(port >= UI_USB_PORT_NUM)
    {
        return;
    }

    usb_data[port].overload = overload ? 1 : 0;
}

void ui_model_usb_trip_overload(uint8_t port)
{
    if(port >= UI_USB_PORT_NUM)
    {
        return;
    }

    usb_data[port].enabled = 0;
    usb_data[port].overload = 1;
}

void ui_model_usb_set_limit_ma(uint8_t port, uint16_t limit_ma)
{
    if(port >= UI_USB_PORT_NUM)
    {
        return;
    }

    if(limit_ma < 100)
    {
        limit_ma = 100;
    }
    else if(limit_ma > 3000)
    {
        limit_ma = 3000;
    }

    usb_data[port].limit_ma = limit_ma;
    if(usb_data[port].enabled)
    {
        usb_data[port].overload = (usb_data[port].ma > limit_ma) ? 1 : 0;
    }
}

void ui_model_weather_set_sensor(uint8_t online,
                                 int16_t temp_x10,
                                 uint16_t hum_x10)
{
    weather_data.sensor_online = online ? 1 : 0;

    if(!weather_data.sensor_online)
    {
        weather_data.temp_x10 = 0;
        weather_data.hum_x10 = 0;
        weather_data.net = "Waiting for sensor";
        return;
    }

    if(hum_x10 > 1000)
    {
        hum_x10 = 1000;
    }

    weather_data.temp_x10 = temp_x10;
    weather_data.hum_x10 = hum_x10;
    weather_data.net = "Local sensor";
}

void ui_model_pomodoro_set_duration_min(uint8_t minutes)
{
    if(minutes < POMODORO_MIN_MINUTES)
    {
        minutes = POMODORO_MIN_MINUTES;
    }
    else if(minutes > POMODORO_MAX_MINUTES)
    {
        minutes = POMODORO_MAX_MINUTES;
    }

    minutes = (uint8_t)(((minutes + POMODORO_STEP_MINUTES / 2) /
                         POMODORO_STEP_MINUTES) *
                        POMODORO_STEP_MINUTES);

    pomodoro_data.duration_sec = minutes * 60;

    if(!pomodoro_data.active)
    {
        pomodoro_data.remain_sec = pomodoro_data.duration_sec;
    }
}

void ui_model_pomodoro_adjust_duration(int8_t step_min)
{
    int16_t minutes;

    if(pomodoro_data.active)
    {
        return;
    }

    minutes = (int16_t)(pomodoro_data.duration_sec / 60) + step_min;

    if(minutes < POMODORO_MIN_MINUTES)
    {
        minutes = POMODORO_MIN_MINUTES;
    }
    else if(minutes > POMODORO_MAX_MINUTES)
    {
        minutes = POMODORO_MAX_MINUTES;
    }

    ui_model_pomodoro_set_duration_min((uint8_t)minutes);
}

void ui_model_pomodoro_start_pause(void)
{
    if(pomodoro_data.active && pomodoro_data.remain_sec == 0)
    {
        ui_model_pomodoro_stop();
        return;
    }

    if(!pomodoro_data.active)
    {
        pomodoro_data.remain_sec = pomodoro_data.duration_sec;
        pomodoro_data.active = 1;
        pomodoro_data.running = 1;
        return;
    }

    pomodoro_data.running = !pomodoro_data.running;
}

void ui_model_pomodoro_stop(void)
{
    pomodoro_data.running = 0;
    pomodoro_data.active = 0;
    pomodoro_data.remain_sec = pomodoro_data.duration_sec;
}
