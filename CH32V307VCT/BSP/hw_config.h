#ifndef __HW_CONFIG_H
#define __HW_CONFIG_H

#include "ch32v30x.h"

/* --- LCD 屏幕引脚定义 (SPI1) --- */
#define LCD_GPIO_PORT       GPIOA
#define LCD_RES_PIN         GPIO_Pin_2
#define LCD_DC_PIN          GPIO_Pin_3
#define LCD_CS_PIN          GPIO_Pin_4
#define LCD_SCK_PIN         GPIO_Pin_5
#define LCD_MOSI_PIN        GPIO_Pin_7

/* --- 能源监测引脚定义 (I2C2) --- */
#define INA_I2C_PORT        GPIOB
#define INA_SCL_PIN         GPIO_Pin_10
#define INA_SDA_PIN         GPIO_Pin_11

/* --- 通信引脚定义 (UART1) --- */
#define WIFI_UART_PORT      GPIOA
#define WIFI_TX_PIN         GPIO_Pin_9
#define WIFI_RX_PIN         GPIO_Pin_10

#endif