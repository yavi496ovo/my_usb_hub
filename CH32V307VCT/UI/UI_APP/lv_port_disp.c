#include "lv_port_disp.h"
#include "bsp_st7789.h"

#define DISP_HOR_RES    ST7789_WIDTH
#define DISP_VER_RES    ST7789_HEIGHT

static lv_disp_draw_buf_t draw_buf;

/* 建议先用小缓冲，省RAM */
static lv_color_t buf1[ST7789_WIDTH * 10];

static void disp_flush(lv_disp_drv_t *disp_drv,
                       const lv_area_t *area,
                       lv_color_t *color_p)
{
    uint16_t x = area->x1;
    uint16_t y = area->y1;
    uint16_t w = area->x2 - area->x1 + 1;
    uint16_t h = area->y2 - area->y1 + 1;

    ST7789_DrawRGB565(x, y, w, h, (uint16_t *)color_p);

    lv_disp_flush_ready(disp_drv);
}

void lv_port_disp_init(void)
{
    static lv_disp_drv_t disp_drv;

    lv_disp_draw_buf_init(&draw_buf, buf1, NULL, ST7789_WIDTH * 10);

    lv_disp_drv_init(&disp_drv);

    disp_drv.hor_res = DISP_HOR_RES;
    disp_drv.ver_res = DISP_VER_RES;
    disp_drv.flush_cb = disp_flush;
    disp_drv.draw_buf = &draw_buf;

    lv_disp_drv_register(&disp_drv);
}