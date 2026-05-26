#ifndef __BSP_AHT20_H
#define __BSP_AHT20_H

#include "ch32v30x.h"
#include <stdint.h>

/*
 * AHT20 temperature/humidity sensor pin map
 * ---------------------------------------------------------------------------
 * SCL : PB10
 * SDA : PB11
 * Bus : software IIC/I2C, GPIO open-drain output.
 *
 * Hardware notes:
 * 1. PB10/PB11 are also the default CH32V307 I2C2 pins. This BSP uses
 *    software I2C for now, matching the style of the existing project and
 *    keeping the same wiring if you later move to hardware I2C2.
 * 2. The current INA219 BSP also uses PB10/PB11. This is OK on one shared
 *    I2C bus: AHT20 uses 7-bit address 0x38, while the current INA219 modules
 *    use 0x40/0x41.
 * 3. Add pull-ups on SCL/SDA if the AHT20 breakout board does not already have
 *    them. 4.7K to 3.3V is a common safe starting value.
 */
#define AHT20_I2C_PORT          GPIOB
#define AHT20_I2C_RCC           RCC_APB2Periph_GPIOB
#define AHT20_SCL_PIN           GPIO_Pin_10
#define AHT20_SDA_PIN           GPIO_Pin_11

/* AHT20 fixed 7-bit I2C address. On a logic analyzer: write 0x70, read 0x71. */
#define AHT20_I2C_ADDR          0x38

/*
 * Fixed-point output used by AHT20_Read().
 * Keeping one decimal digit avoids pulling float formatting into the UI path.
 */
typedef struct
{
    int16_t temp_x10;       /* Temperature in 0.1 C. Example: 253 means 25.3 C. */
    uint16_t hum_x10;       /* Relative humidity in 0.1 %RH. Example: 586 means 58.6 %. */
    uint8_t online;         /* 1 when the last read was valid; 0 on NACK/busy/CRC failure. */
} aht20_data_t;

/*
 * Initialize the AHT20.
 * Return 1 when the sensor ACKs and the calibration-enable bit is ready.
 * Return 0 when no sensor is present or initialization fails.
 */
uint8_t AHT20_Init(void);

/*
 * Soft reset the AHT20 and run initialization again.
 * Useful after wiring is fixed or when the bus has recovered from a bad state.
 */
uint8_t AHT20_SoftReset(void);

/*
 * Probe the bus for AHT20 response.
 * This only checks communication; it does not update UI data.
 */
uint8_t AHT20_IsConnected(void);

/*
 * Read one temperature/humidity sample.
 * Return 1 when data is valid. Return 0 and set data->online to 0 on failure.
 */
uint8_t AHT20_Read(aht20_data_t *data);

/*
 * Scheduler-friendly scan task.
 * It is intentionally not enabled in scheduler.c while the module is not wired.
 * After wiring the sensor, add Task_AHT20Scan to task_list with a 1000~3000 ms
 * period.
 */
void Task_AHT20Scan(void);

#endif
