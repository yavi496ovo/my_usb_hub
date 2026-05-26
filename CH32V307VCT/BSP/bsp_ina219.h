#ifndef __BSP_INA219_H
#define __BSP_INA219_H

#include "ch32v30x.h"
#include <stdint.h>

/* Number of INA219 sensors currently wired. */
#define INA219_PORT_NUM     2

/* INA219 7-bit addresses. Change A0/A1 pads for extra modules. */
#define INA219_ADDR_0       0x40
#define INA219_ADDR_1       0x41

/*
 * USB output power control.
 * Set USB_PWR_CTRL_ENABLE to 1 only after the real USB power-switch
 * EN pins are confirmed, then update USBx_PWR_EN_PORT/PIN below.
 */
#define USB_PWR_CTRL_ENABLE     1
#define USB_PWR_EN_ACTIVE_HIGH  1

#define USB1_PWR_EN_PORT        GPIOC
#define USB1_PWR_EN_PIN         GPIO_Pin_0
#define USB2_PWR_EN_PORT        GPIOC
#define USB2_PWR_EN_PIN         GPIO_Pin_1
#define USB3_PWR_EN_PORT        GPIOC
#define USB3_PWR_EN_PIN         GPIO_Pin_2
#define USB4_PWR_EN_PORT        GPIOC
#define USB4_PWR_EN_PIN         GPIO_Pin_3

typedef struct
{
    uint16_t mv;
    uint16_t ma;
    uint16_t mw;
    uint8_t online;
} ina219_data_t;

void INA219_InitAll(void);
uint8_t INA219_ReadPort(uint8_t port, ina219_data_t *data);
void USBPower_Init(void);
void USBPower_SetEnabled(uint8_t port, uint8_t enabled);
void Task_INA219Scan(void);

#endif
