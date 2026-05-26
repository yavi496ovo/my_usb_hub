#ifndef __BSP_ST7789_H
#define __BSP_ST7789_H

#include "ch32v30x.h"
#include <stdint.h>

// CH32V307 标准外设库
// ST7789
// SPI1
// DMA发送
// RGB565
// LVGL区域刷新

/* ================= 屏幕分辨率配置 =================
 * 如果你的屏幕是竖屏 240x320，就改成：
 * #define ST7789_WIDTH   240
 * #define ST7789_HEIGHT  320
 *
 * 如果你做横屏 UI，推荐：
 * #define ST7789_WIDTH   320
 * #define ST7789_HEIGHT  240
 */
#define ST7789_WIDTH    320
#define ST7789_HEIGHT   240

/* ================= 颜色定义 RGB565 ================= */
#define ST7789_BLACK    0x0000
#define ST7789_WHITE    0xFFFF
#define ST7789_RED      0xF800
#define ST7789_GREEN    0x07E0
#define ST7789_BLUE     0x001F
#define ST7789_YELLOW   0xFFE0
#define ST7789_CYAN     0x07FF
#define ST7789_MAGENTA  0xF81F
#define ST7789_ORANGE   0xFD20

void ST7789_Init(void);
void ST7789_SetBacklight(uint8_t on);

void ST7789_FillScreen(uint16_t color);
void ST7789_FillRect(uint16_t x,
                     uint16_t y,
                     uint16_t w,
                     uint16_t h,
                     uint16_t color);

/* LVGL flush 可以直接调用这个函数 */
void ST7789_DrawRGB565(uint16_t x,
                       uint16_t y,
                       uint16_t w,
                       uint16_t h,
                       const uint16_t *color);

void ST7789_SetWindow(uint16_t x0,
                      uint16_t y0,
                      uint16_t x1,
                      uint16_t y1);

void ST7789_WaitDMA(void);

#endif