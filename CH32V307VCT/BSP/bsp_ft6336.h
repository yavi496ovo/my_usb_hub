#ifndef __BSP_FT6336_H
#define __BSP_FT6336_H

#include "ch32v30x_gpio.h"
#include "stdio.h"
#include "stdint.h"

/* 软件I2C GPIO定义 */
#define FT6336_SCL_PORT    GPIOB
#define FT6336_SCL_PIN     GPIO_Pin_6

#define FT6336_SDA_PORT    GPIOB
#define FT6336_SDA_PIN     GPIO_Pin_7

/* 复位/中断脚 */
#define FT6336_RST_PORT    GPIOB
#define FT6336_RST_PIN     GPIO_Pin_9

#define FT6336_INT_PORT    GPIOB
#define FT6336_INT_PIN     GPIO_Pin_8

/* FT6336寄存器地址 */
#define FT6336_REG_CHIP_ID      0xA8
#define FT6336_REG_VENDOR_ID    0xA9

/* 初始化/复位/读取ID */
void FT6336_Init(void);
void FT6336_Reset(void);
uint8_t FT6336_ReadID(void);


/* 软件I2C操作函数 */
void SoftI2C_Init(void);
uint8_t FT6336_I2C_WriteByte(uint8_t addr, uint8_t reg, uint8_t data);
uint8_t FT6336_I2C_ReadBytes(uint8_t addr, uint8_t reg, uint8_t *buf, uint8_t len);
uint8_t FT6336_ReadTouch(uint16_t *x, uint16_t *y);
void FT6336_I2C_Scan(void);
void FT6336_Pin_Test(void);

#endif


