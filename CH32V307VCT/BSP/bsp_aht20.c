#include "bsp_aht20.h"
#include "debug.h"
#include "ui_manager.h"
#include "ui_model.h"

/*
 * AHT20 command bytes:
 * - 0xBE 0x08 0x00: initialization / calibration enable
 * - 0xAC 0x33 0x00: trigger one temperature/humidity measurement
 * - 0xBA          : soft reset
 *
 * Important: the commonly mentioned 0x71 is not a register command here. It is
 * the 8-bit I2C read address frame for 7-bit address 0x38.
 */
#define AHT20_CMD_INIT          0xBE
#define AHT20_CMD_MEASURE       0xAC
#define AHT20_CMD_RESET         0xBA

/* Status byte bits. */
#define AHT20_STATUS_BUSY       0x80
#define AHT20_STATUS_CALIB      0x08

/* 4 us half-period gives roughly 100 kHz software I2C with some wiring margin. */
#define AHT20_I2C_DELAY_US      4

/* CRC8: initial value 0xFF, polynomial x8 + x5 + x4 + 1 => 0x31. */
#define AHT20_CRC8_INIT         0xFF
#define AHT20_CRC8_POLY         0x31

static uint8_t aht20_initialized = 0;

/* ========================= Software I2C primitives ========================= */

static void AHT20_I2C_Delay(void)
{
    Delay_Us(AHT20_I2C_DELAY_US);
}

static void AHT20_SCL_HIGH(void)
{
    GPIO_SetBits(AHT20_I2C_PORT, AHT20_SCL_PIN);
}

static void AHT20_SCL_LOW(void)
{
    GPIO_ResetBits(AHT20_I2C_PORT, AHT20_SCL_PIN);
}

static void AHT20_SDA_HIGH(void)
{
    /* Open-drain write 1 releases SDA; the pull-up resistor drives it high. */
    GPIO_SetBits(AHT20_I2C_PORT, AHT20_SDA_PIN);
}

static void AHT20_SDA_LOW(void)
{
    GPIO_ResetBits(AHT20_I2C_PORT, AHT20_SDA_PIN);
}

static uint8_t AHT20_SDA_READ(void)
{
    return GPIO_ReadInputDataBit(AHT20_I2C_PORT, AHT20_SDA_PIN);
}

static void AHT20_I2C_GPIO_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(AHT20_I2C_RCC, ENABLE);

    /*
     * I2C needs both master and slave to be able to pull the line low.
     * GPIO_Mode_Out_OD is used for that wired-AND behavior.
     */
    GPIO_InitStructure.GPIO_Pin = AHT20_SCL_PIN | AHT20_SDA_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_OD;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(AHT20_I2C_PORT, &GPIO_InitStructure);

    AHT20_SCL_HIGH();
    AHT20_SDA_HIGH();
}

static void AHT20_I2C_Start(void)
{
    AHT20_SDA_HIGH();
    AHT20_SCL_HIGH();
    AHT20_I2C_Delay();

    AHT20_SDA_LOW();
    AHT20_I2C_Delay();

    AHT20_SCL_LOW();
}

static void AHT20_I2C_Stop(void)
{
    AHT20_SCL_LOW();
    AHT20_SDA_LOW();
    AHT20_I2C_Delay();

    AHT20_SCL_HIGH();
    AHT20_I2C_Delay();

    AHT20_SDA_HIGH();
    AHT20_I2C_Delay();
}

static uint8_t AHT20_I2C_WaitAck(void)
{
    uint8_t timeout = 0;

    AHT20_SDA_HIGH();
    AHT20_I2C_Delay();

    AHT20_SCL_HIGH();
    AHT20_I2C_Delay();

    while(AHT20_SDA_READ())
    {
        timeout++;
        if(timeout > 200)
        {
            AHT20_SCL_LOW();
            return 0;
        }
    }

    AHT20_SCL_LOW();
    return 1;
}

static void AHT20_I2C_Ack(void)
{
    AHT20_SCL_LOW();
    AHT20_SDA_LOW();
    AHT20_I2C_Delay();

    AHT20_SCL_HIGH();
    AHT20_I2C_Delay();

    AHT20_SCL_LOW();
    AHT20_SDA_HIGH();
}

static void AHT20_I2C_NAck(void)
{
    AHT20_SCL_LOW();
    AHT20_SDA_HIGH();
    AHT20_I2C_Delay();

    AHT20_SCL_HIGH();
    AHT20_I2C_Delay();

    AHT20_SCL_LOW();
}

static uint8_t AHT20_I2C_WriteByte(uint8_t data)
{
    uint8_t i;

    for(i = 0; i < 8; i++)
    {
        AHT20_SCL_LOW();

        if(data & 0x80)
            AHT20_SDA_HIGH();
        else
            AHT20_SDA_LOW();

        data <<= 1;

        AHT20_I2C_Delay();
        AHT20_SCL_HIGH();
        AHT20_I2C_Delay();
    }

    AHT20_SCL_LOW();
    return AHT20_I2C_WaitAck();
}

static uint8_t AHT20_I2C_ReadByte(uint8_t ack)
{
    uint8_t i;
    uint8_t data = 0;

    AHT20_SDA_HIGH();

    for(i = 0; i < 8; i++)
    {
        data <<= 1;

        AHT20_SCL_LOW();
        AHT20_I2C_Delay();

        AHT20_SCL_HIGH();
        AHT20_I2C_Delay();

        if(AHT20_SDA_READ())
        {
            data |= 0x01;
        }
    }

    AHT20_SCL_LOW();

    if(ack)
        AHT20_I2C_Ack();
    else
        AHT20_I2C_NAck();

    return data;
}

/* ========================= AHT20 command helpers ========================= */

static uint8_t AHT20_WriteCommand(uint8_t cmd, uint8_t p0, uint8_t p1, uint8_t param_len)
{
    AHT20_I2C_Start();

    if(!AHT20_I2C_WriteByte(AHT20_I2C_ADDR << 1))
    {
        AHT20_I2C_Stop();
        return 0;
    }

    if(!AHT20_I2C_WriteByte(cmd))
    {
        AHT20_I2C_Stop();
        return 0;
    }

    if(param_len >= 1 && !AHT20_I2C_WriteByte(p0))
    {
        AHT20_I2C_Stop();
        return 0;
    }

    if(param_len >= 2 && !AHT20_I2C_WriteByte(p1))
    {
        AHT20_I2C_Stop();
        return 0;
    }

    AHT20_I2C_Stop();
    return 1;
}

static uint8_t AHT20_ReadBytes(uint8_t *buf, uint8_t len)
{
    uint8_t i;

    if(buf == 0 || len == 0)
    {
        return 0;
    }

    AHT20_I2C_Start();

    if(!AHT20_I2C_WriteByte((AHT20_I2C_ADDR << 1) | 0x01))
    {
        AHT20_I2C_Stop();
        return 0;
    }

    for(i = 0; i < len; i++)
    {
        buf[i] = AHT20_I2C_ReadByte((i < (len - 1)) ? 1 : 0);
    }

    AHT20_I2C_Stop();
    return 1;
}

static uint8_t AHT20_ReadStatus(uint8_t *status)
{
    if(status == 0)
    {
        return 0;
    }

    /*
     * Read one byte directly from address 0x38 with the read bit set.
     * On the wire this first byte is 0x71.
     */
    return AHT20_ReadBytes(status, 1);
}

static uint8_t AHT20_CalcCrc8(const uint8_t *buf, uint8_t len)
{
    uint8_t crc = AHT20_CRC8_INIT;
    uint8_t i;
    uint8_t bit;

    for(i = 0; i < len; i++)
    {
        crc ^= buf[i];

        for(bit = 0; bit < 8; bit++)
        {
            if(crc & 0x80)
                crc = (uint8_t)((crc << 1) ^ AHT20_CRC8_POLY);
            else
                crc <<= 1;
        }
    }

    return crc;
}

static void AHT20_ClearData(aht20_data_t *data)
{
    if(data != 0)
    {
        data->temp_x10 = 0;
        data->hum_x10 = 0;
        data->online = 0;
    }
}

uint8_t AHT20_Init(void)
{
    uint8_t status = 0;

    AHT20_I2C_GPIO_Init();

    /*
     * The datasheet asks for at least 40 ms after power-on before checking the
     * status byte or triggering a measurement.
     */
    Delay_Ms(40);

    if(!AHT20_ReadStatus(&status))
    {
        aht20_initialized = 0;
        return 0;
    }

    /*
     * Bit 3 is the calibration-enable bit. Most modules come up ready. If it is
     * not set, send the initialization command and check again.
     */
    if((status & AHT20_STATUS_CALIB) == 0)
    {
        if(!AHT20_WriteCommand(AHT20_CMD_INIT, 0x08, 0x00, 2))
        {
            aht20_initialized = 0;
            return 0;
        }

        Delay_Ms(10);

        if(!AHT20_ReadStatus(&status) || ((status & AHT20_STATUS_CALIB) == 0))
        {
            aht20_initialized = 0;
            return 0;
        }
    }

    aht20_initialized = 1;
    return 1;
}

uint8_t AHT20_SoftReset(void)
{
    AHT20_I2C_GPIO_Init();

    if(!AHT20_WriteCommand(AHT20_CMD_RESET, 0, 0, 0))
    {
        aht20_initialized = 0;
        return 0;
    }

    aht20_initialized = 0;
    Delay_Ms(20);

    return AHT20_Init();
}

uint8_t AHT20_IsConnected(void)
{
    uint8_t status;

    AHT20_I2C_GPIO_Init();
    return AHT20_ReadStatus(&status);
}

uint8_t AHT20_Read(aht20_data_t *data)
{
    uint8_t raw[7];
    uint8_t retry;
    uint32_t hum_raw;
    uint32_t temp_raw;
    uint32_t hum_x10;
    int32_t temp_x10;

    AHT20_ClearData(data);

    if(data == 0)
    {
        return 0;
    }

    if(!aht20_initialized && !AHT20_Init())
    {
        return 0;
    }

    /*
     * AHT20 is not a continuous-output sensor. Trigger one conversion first,
     * then wait for conversion to finish before reading the result bytes.
     */
    if(!AHT20_WriteCommand(AHT20_CMD_MEASURE, 0x33, 0x00, 2))
    {
        aht20_initialized = 0;
        return 0;
    }

    Delay_Ms(80);

    /*
     * Return format:
     * raw[0]    : status byte
     * raw[1..5] : 20-bit humidity + 20-bit temperature
     * raw[6]    : CRC8 over raw[0..5]
     */
    for(retry = 0; retry < 3; retry++)
    {
        if(!AHT20_ReadBytes(raw, sizeof(raw)))
        {
            aht20_initialized = 0;
            return 0;
        }

        if((raw[0] & AHT20_STATUS_BUSY) == 0)
        {
            break;
        }

        Delay_Ms(2);
    }

    if(raw[0] & AHT20_STATUS_BUSY)
    {
        return 0;
    }

    if(AHT20_CalcCrc8(raw, 6) != raw[6])
    {
        return 0;
    }

    hum_raw = ((uint32_t)raw[1] << 12) |
              ((uint32_t)raw[2] << 4) |
              ((uint32_t)raw[3] >> 4);

    temp_raw = (((uint32_t)raw[3] & 0x0F) << 16) |
               ((uint32_t)raw[4] << 8) |
               raw[5];

    /*
     * Datasheet formulas:
     *   RH% = hum_raw / 2^20 * 100
     *   T(C) = temp_raw / 2^20 * 200 - 50
     *
     * The result is scaled by 10 and rounded to one decimal digit.
     */
    hum_x10 = (hum_raw * 1000UL + 524288UL) / 1048576UL;
    temp_x10 = (int32_t)((temp_raw * 2000UL + 524288UL) / 1048576UL) - 500;

    if(hum_x10 > 1000UL)
    {
        hum_x10 = 1000UL;
    }

    data->temp_x10 = (int16_t)temp_x10;
    data->hum_x10 = (uint16_t)hum_x10;
    data->online = 1;

    return 1;
}

void Task_AHT20Scan(void)
{
    aht20_data_t data;
    uint8_t success = 0;
    uint8_t retry;

    /*
     * Temperature and humidity move slowly, so a 1000~3000 ms scheduler period
     * is enough. Retry once to smooth over occasional bus misses.
     */
    for(retry = 0; retry < 2; retry++)
    {
        if(AHT20_Read(&data))
        {
            success = 1;
            break;
        }

        Delay_Ms(10);
    }

    if(success)
    {
        ui_model_weather_set_sensor(1, data.temp_x10, data.hum_x10);
    }
    else
    {
        ui_model_weather_set_sensor(0, 0, 0);
    }

    ui_manager_refresh();
}
