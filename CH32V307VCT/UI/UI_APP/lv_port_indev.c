/**
 * @file lv_port_indev.c
 */

#if 1

/*********************
 *      INCLUDES
 *********************/
#include "lv_port_indev.h"
#include "lvgl.h"
#include "bsp_ft6336.h"

/*********************
 *      DEFINES
 *********************/

/**********************
 *      TYPEDEFS
 **********************/

/**********************
 *  STATIC PROTOTYPES
 **********************/

static void touchpad_init(void);
static void touchpad_read(lv_indev_drv_t * indev_drv, lv_indev_data_t * data);
static bool touchpad_is_pressed(void);
static void touchpad_get_xy(lv_coord_t * x, lv_coord_t * y);

static void mouse_init(void);
static void mouse_read(lv_indev_drv_t * indev_drv, lv_indev_data_t * data);
static bool mouse_is_pressed(void);
static void mouse_get_xy(lv_coord_t * x, lv_coord_t * y);

static void keypad_init(void);
static void keypad_read(lv_indev_drv_t * indev_drv, lv_indev_data_t * data);
static uint32_t keypad_get_key(void);

static void encoder_init(void);
static void encoder_read(lv_indev_drv_t * indev_drv, lv_indev_data_t * data);
static void encoder_handler(void);

static void button_init(void);
static void button_read(lv_indev_drv_t * indev_drv, lv_indev_data_t * data);
static int8_t button_get_pressed_id(void);
static bool button_is_pressed(uint8_t id);

/**********************
 *  STATIC VARIABLES
 **********************/
lv_indev_t * indev_touchpad;
lv_indev_t * indev_mouse;
lv_indev_t * indev_keypad;
lv_indev_t * indev_encoder;
lv_indev_t * indev_button;

static int32_t encoder_diff;
static lv_indev_state_t encoder_state;



/**********************
 *      MACROS
 **********************/

/**********************
 *   GLOBAL FUNCTIONS
 **********************/

// void lv_port_indev_init(void)
// {
//     static lv_indev_drv_t indev_drv;

//     /*Initialize your touchpad if you have*/
//     touchpad_init();

//     /*Register a touchpad input device*/
//     lv_indev_drv_init(&indev_drv);
//     indev_drv.type = LV_INDEV_TYPE_POINTER;
//     indev_drv.read_cb = touchpad_read;
//     indev_touchpad = lv_indev_drv_register(&indev_drv);

//     /*Initialize your mouse if you have*/
//     mouse_init();

//     /*Register a mouse input device*/
//     lv_indev_drv_init(&indev_drv);
//     indev_drv.type = LV_INDEV_TYPE_POINTER;
//     indev_drv.read_cb = mouse_read;
//     indev_mouse = lv_indev_drv_register(&indev_drv);

//     /*Set cursor. For simplicity set a HOME symbol now.*/
//     lv_obj_t * mouse_cursor = lv_img_create(lv_scr_act());
//     lv_img_set_src(mouse_cursor, LV_SYMBOL_HOME);
//     lv_indev_set_cursor(indev_mouse, mouse_cursor);

//     /*Initialize your keypad or keyboard if you have*/
//     keypad_init();

//     /*Register a keypad input device*/
//     lv_indev_drv_init(&indev_drv);
//     indev_drv.type = LV_INDEV_TYPE_KEYPAD;
//     indev_drv.read_cb = keypad_read;
//     indev_keypad = lv_indev_drv_register(&indev_drv);

//     /*Initialize your encoder if you have*/
//     encoder_init();

//     /*Register a encoder input device*/
//     lv_indev_drv_init(&indev_drv);
//     indev_drv.type = LV_INDEV_TYPE_ENCODER;
//     indev_drv.read_cb = encoder_read;
//     indev_encoder = lv_indev_drv_register(&indev_drv);

//     /*Initialize your button if you have*/
//     button_init();

//     /*Register a button input device*/
//     lv_indev_drv_init(&indev_drv);
//     indev_drv.type = LV_INDEV_TYPE_BUTTON;
//     indev_drv.read_cb = button_read;
//     indev_button = lv_indev_drv_register(&indev_drv);

//     /*Assign buttons to points on the screen*/
//     static const lv_point_t btn_points[2] = {
//         {10, 10},
//         {40, 100},
//     };
//     lv_indev_set_button_points(indev_button, btn_points);
    
// }

void lv_port_indev_init(void)
{
    static lv_indev_drv_t indev_drv;

    lv_indev_drv_init(&indev_drv);

    indev_drv.type = LV_INDEV_TYPE_POINTER;
    indev_drv.read_cb = touchpad_read;

    lv_indev_drv_register(&indev_drv);
}

/**********************
 *   STATIC FUNCTIONS
 **********************/

/*------------------
 * Touchpad
 * -----------------*/

static void touchpad_init(void)
{
    /*Your code comes here*/
}

/*Will be called by the library to read the touchpad*/
static void touchpad_read(lv_indev_drv_t *indev_drv,
                          lv_indev_data_t *data)
{
    static uint16_t last_x = 0;
    static uint16_t last_y = 0;

    uint16_t x, y;

    if(FT6336_ReadTouch(&x, &y))
    {
        last_x = x;
        last_y = y;

        data->point.x = last_x;
        data->point.y = last_y;
        data->state = LV_INDEV_STATE_PR;
    }
    else
    {
        data->point.x = last_x;
        data->point.y = last_y;
        data->state = LV_INDEV_STATE_REL;
    }
}



static bool touchpad_is_pressed(void)
{
    return false;
}

static void touchpad_get_xy(lv_coord_t * x, lv_coord_t * y)
{
    (*x) = 0;
    (*y) = 0;
}

/*------------------
 * Mouse
 * -----------------*/

static void mouse_init(void)
{
    /*Your code comes here*/
}

static void mouse_read(lv_indev_drv_t * indev_drv, lv_indev_data_t * data)
{
    mouse_get_xy(&data->point.x, &data->point.y);

    if(mouse_is_pressed()) {
        data->state = LV_INDEV_STATE_PR;
    }
    else {
        data->state = LV_INDEV_STATE_REL;
    }
}

static bool mouse_is_pressed(void)
{
    return false;
}

static void mouse_get_xy(lv_coord_t * x, lv_coord_t * y)
{
    (*x) = 0;
    (*y) = 0;
}

/*------------------
 * Keypad
 * -----------------*/

static void keypad_init(void)
{
    /*Your code comes here*/
}

static void keypad_read(lv_indev_drv_t * indev_drv, lv_indev_data_t * data)
{
    static uint32_t last_key = 0;

    mouse_get_xy(&data->point.x, &data->point.y);

    uint32_t act_key = keypad_get_key();
    if(act_key != 0) {
        data->state = LV_INDEV_STATE_PR;

        switch(act_key) {
            case 1:
                act_key = LV_KEY_NEXT;
                break;
            case 2:
                act_key = LV_KEY_PREV;
                break;
            case 3:
                act_key = LV_KEY_LEFT;
                break;
            case 4:
                act_key = LV_KEY_RIGHT;
                break;
            case 5:
                act_key = LV_KEY_ENTER;
                break;
        }

        last_key = act_key;
    }
    else {
        data->state = LV_INDEV_STATE_REL;
    }

    data->key = last_key;
}

static uint32_t keypad_get_key(void)
{
    return 0;
}

/*------------------
 * Encoder
 * -----------------*/

static void encoder_init(void)
{
    /*Your code comes here*/
}

static void encoder_read(lv_indev_drv_t * indev_drv, lv_indev_data_t * data)
{
    data->enc_diff = encoder_diff;
    data->state = encoder_state;
}

static void encoder_handler(void)
{
    encoder_diff += 0;
    encoder_state = LV_INDEV_STATE_REL;
}

/*------------------
 * Button
 * -----------------*/

static void button_init(void)
{
    /*Your code comes here*/
}

static void button_read(lv_indev_drv_t * indev_drv, lv_indev_data_t * data)
{
    static uint8_t last_btn = 0;

    int8_t btn_act = button_get_pressed_id();

    if(btn_act >= 0) {
        data->state = LV_INDEV_STATE_PR;
        last_btn = btn_act;
    }
    else {
        data->state = LV_INDEV_STATE_REL;
    }

    data->btn_id = last_btn;
}

static int8_t button_get_pressed_id(void)
{
    uint8_t i;

    for(i = 0; i < 2; i++) {
        if(button_is_pressed(i)) {
            return i;
        }
    }

    return -1;
}

static bool button_is_pressed(uint8_t id)
{
    return false;
}

#else

typedef int keep_pedantic_happy;
#endif
