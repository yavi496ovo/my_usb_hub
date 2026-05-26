#include "bsp_ina219.h"
#include "hw_config.h"
#include "debug.h"
#include "ui_model.h"
#include "ui_manager.h"

/* INA219 寄存器地址 */
#define INA219_REG_CONFIG       0x00
#define INA219_REG_BUS_VOLTAGE  0x02
#define INA219_REG_POWER        0x03
#define INA219_REG_CURRENT      0x04
#define INA219_REG_CALIBRATION  0x05

/*
 * 常见 INA219 模块默认分流电阻是 0.1R。
 * 这里采用常用 32V / 2A 标定：
 * Current_LSB ≈ 100uA
 * current register / 10 = mA
 * power register * 2 = mW
 */
#define INA219_CAL_VALUE        4096

static const uint8_t ina219_addr_table[INA219_PORT_NUM] =
{
    INA219_ADDR_0,
    INA219_ADDR_1
};

#if USB_PWR_CTRL_ENABLE
static GPIO_TypeDef * const usb_pwr_port[UI_USB_PORT_NUM] =
{
    USB1_PWR_EN_PORT,
    USB2_PWR_EN_PORT,
    USB3_PWR_EN_PORT,
    USB4_PWR_EN_PORT
};

static const uint16_t usb_pwr_pin[UI_USB_PORT_NUM] =
{
    USB1_PWR_EN_PIN,
    USB2_PWR_EN_PIN,
    USB3_PWR_EN_PIN,
    USB4_PWR_EN_PIN
};

static uint32_t USBPower_GetPortClock(GPIO_TypeDef *port)
{
    if(port == GPIOA)
        return RCC_APB2Periph_GPIOA;
    if(port == GPIOB)
        return RCC_APB2Periph_GPIOB;
    if(port == GPIOC)
        return RCC_APB2Periph_GPIOC;
    if(port == GPIOD)
        return RCC_APB2Periph_GPIOD;
    if(port == GPIOE)
        return RCC_APB2Periph_GPIOE;
    return 0;
}
#endif

void USBPower_SetEnabled(uint8_t port, uint8_t enabled)
{
#if USB_PWR_CTRL_ENABLE
    if(port >= UI_USB_PORT_NUM)
    {
        return;
    }

    if(enabled)
    {
    #if USB_PWR_EN_ACTIVE_HIGH
        GPIO_SetBits(usb_pwr_port[port], usb_pwr_pin[port]);
    #else
        GPIO_ResetBits(usb_pwr_port[port], usb_pwr_pin[port]);
    #endif
    }
    else
    {
    #if USB_PWR_EN_ACTIVE_HIGH
        GPIO_ResetBits(usb_pwr_port[port], usb_pwr_pin[port]);
    #else
        GPIO_SetBits(usb_pwr_port[port], usb_pwr_pin[port]);
    #endif
    }
#else
    (void)port;
    (void)enabled;
#endif
}

void USBPower_Init(void)
{
#if USB_PWR_CTRL_ENABLE
    GPIO_InitTypeDef GPIO_InitStructure;
    uint8_t i;

    for(i = 0; i < UI_USB_PORT_NUM; i++)
    {
        uint32_t clk = USBPower_GetPortClock(usb_pwr_port[i]);
        if(clk != 0)
        {
            RCC_APB2PeriphClockCmd(clk, ENABLE);
        }

        GPIO_InitStructure.GPIO_Pin = usb_pwr_pin[i];
        GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
        GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
        GPIO_Init(usb_pwr_port[i], &GPIO_InitStructure);
        USBPower_SetEnabled(i, 1);
    }
#endif
}

/* ================= 软件 I2C 基础操作 ================= */

static void INA_I2C_Delay(void)
{
    Delay_Us(4);
}

static void INA_SCL_HIGH(void)
{
    GPIO_SetBits(INA_I2C_PORT, INA_SCL_PIN);
}

static void INA_SCL_LOW(void)
{
    GPIO_ResetBits(INA_I2C_PORT, INA_SCL_PIN);
}

static void INA_SDA_HIGH(void)
{
    GPIO_SetBits(INA_I2C_PORT, INA_SDA_PIN);
}

static void INA_SDA_LOW(void)
{
    GPIO_ResetBits(INA_I2C_PORT, INA_SDA_PIN);
}

static uint8_t INA_SDA_READ(void)
{
    return GPIO_ReadInputDataBit(INA_I2C_PORT, INA_SDA_PIN);
}

static void INA_I2C_GPIO_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);

    /*
     * 软件 I2C 推荐使用开漏输出。
     * 写 1 表示释放总线，由外部上拉拉高。
     */
    GPIO_InitStructure.GPIO_Pin = INA_SCL_PIN | INA_SDA_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_OD;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(INA_I2C_PORT, &GPIO_InitStructure);

    INA_SCL_HIGH();
    INA_SDA_HIGH();
}

static void INA_I2C_Start(void)
{
    INA_SDA_HIGH();
    INA_SCL_HIGH();
    INA_I2C_Delay();

    INA_SDA_LOW();
    INA_I2C_Delay();

    INA_SCL_LOW();
}

static void INA_I2C_Stop(void)
{
    INA_SCL_LOW();
    INA_SDA_LOW();
    INA_I2C_Delay();

    INA_SCL_HIGH();
    INA_I2C_Delay();

    INA_SDA_HIGH();
    INA_I2C_Delay();
}

static uint8_t INA_I2C_WaitAck(void)
{
    uint8_t timeout = 0;

    INA_SDA_HIGH();
    INA_I2C_Delay();

    INA_SCL_HIGH();
    INA_I2C_Delay();

    while(INA_SDA_READ())
    {
        timeout++;
        if(timeout > 200)
        {
            INA_SCL_LOW();
            return 0;
        }
    }

    INA_SCL_LOW();
    return 1;
}

static void INA_I2C_Ack(void)
{
    INA_SCL_LOW();
    INA_SDA_LOW();
    INA_I2C_Delay();

    INA_SCL_HIGH();
    INA_I2C_Delay();

    INA_SCL_LOW();
    INA_SDA_HIGH();
}

static void INA_I2C_NAck(void)
{
    INA_SCL_LOW();
    INA_SDA_HIGH();
    INA_I2C_Delay();

    INA_SCL_HIGH();
    INA_I2C_Delay();

    INA_SCL_LOW();
}

static uint8_t INA_I2C_WriteByte(uint8_t data)
{
    uint8_t i;

    for(i = 0; i < 8; i++)
    {
        INA_SCL_LOW();

        if(data & 0x80)
            INA_SDA_HIGH();
        else
            INA_SDA_LOW();

        data <<= 1;

        INA_I2C_Delay();
        INA_SCL_HIGH();
        INA_I2C_Delay();
    }

    INA_SCL_LOW();

    return INA_I2C_WaitAck();
}

static uint8_t INA_I2C_ReadByte(uint8_t ack)
{
    uint8_t i;
    uint8_t data = 0;

    INA_SDA_HIGH();

    for(i = 0; i < 8; i++)
    {
        data <<= 1;

        INA_SCL_LOW();
        INA_I2C_Delay();

        INA_SCL_HIGH();
        INA_I2C_Delay();

        if(INA_SDA_READ())
        {
            data |= 0x01;
        }
    }

    INA_SCL_LOW();

    if(ack)
        INA_I2C_Ack();
    else
        INA_I2C_NAck();

    return data;
}

/* ================= INA219 寄存器读写 ================= */

static uint8_t INA219_WriteReg(uint8_t addr, uint8_t reg, uint16_t value)
{
    INA_I2C_Start();

    if(!INA_I2C_WriteByte(addr << 1))
    {
        INA_I2C_Stop();
        return 0;
    }

    if(!INA_I2C_WriteByte(reg))
    {
        INA_I2C_Stop();
        return 0;
    }

    if(!INA_I2C_WriteByte((uint8_t)(value >> 8)))
    {
        INA_I2C_Stop();
        return 0;
    }

    if(!INA_I2C_WriteByte((uint8_t)(value & 0xFF)))
    {
        INA_I2C_Stop();
        return 0;
    }

    INA_I2C_Stop();
    return 1;
}

static uint8_t INA219_ReadReg(uint8_t addr, uint8_t reg, uint16_t *value)
{
    uint8_t high;
    uint8_t low;

    INA_I2C_Start();

    if(!INA_I2C_WriteByte(addr << 1))
    {
        INA_I2C_Stop();
        return 0;
    }

    if(!INA_I2C_WriteByte(reg))
    {
        INA_I2C_Stop();
        return 0;
    }

    INA_I2C_Start();

    if(!INA_I2C_WriteByte((addr << 1) | 0x01))
    {
        INA_I2C_Stop();
        return 0;
    }

    high = INA_I2C_ReadByte(1);
    low  = INA_I2C_ReadByte(0);

    INA_I2C_Stop();

    *value = ((uint16_t)high << 8) | low;
    return 1;
}

static void INA219_InitOne(uint8_t addr)
{
    /*
     * 配置说明：
     * 0x399F 是常用配置：
     * - 总线电压范围 32V
     * - PGA 增益 ±320mV
     * - Bus ADC 12bit
     * - Shunt ADC 12bit
     * - Shunt + Bus 连续转换
     */
    INA219_WriteReg(addr, INA219_REG_CONFIG, 0x399F);

    /*
     * 写入校准寄存器后，CURRENT 和 POWER 寄存器才有有效意义。
     */
    INA219_WriteReg(addr, INA219_REG_CALIBRATION, INA219_CAL_VALUE);
}

void INA219_InitAll(void)
{
    uint8_t i;

    INA_I2C_GPIO_Init();
    USBPower_Init();

    for(i = 0; i < INA219_PORT_NUM; i++)
    {
        INA219_InitOne(ina219_addr_table[i]);
        ui_model_usb_set_monitored(i, 1);
    }
}

uint8_t INA219_ReadPort(uint8_t port, ina219_data_t *data)
{
    uint8_t addr;
    uint16_t bus_raw;
    uint16_t current_raw;
    uint16_t power_raw;
    int16_t current_signed;

    if(port >= INA219_PORT_NUM || data == 0)
    {
        return 0;
    }

    addr = ina219_addr_table[port];

    /*
     * 部分 INA219 在运行一段时间后，校准寄存器可能需要重写。
     * 每次读取前写一次，简单可靠。
     */
    INA219_WriteReg(addr, INA219_REG_CALIBRATION, INA219_CAL_VALUE);

    if(!INA219_ReadReg(addr, INA219_REG_BUS_VOLTAGE, &bus_raw))
    {
        data->mv = 0;
        data->ma = 0;
        data->mw = 0;
        data->online = 0;
        return 0;
    }

    if(!INA219_ReadReg(addr, INA219_REG_CURRENT, &current_raw))
    {
        data->mv = 0;
        data->ma = 0;
        data->mw = 0;
        data->online = 0;
        return 0;
    }

    if(!INA219_ReadReg(addr, INA219_REG_POWER, &power_raw))
    {
        data->mv = 0;
        data->ma = 0;
        data->mw = 0;
        data->online = 0;
        return 0;
    }

    /*
     * BUS_VOLTAGE 寄存器：
     * bit15:3 为电压数据，LSB = 4mV。
     */
    data->mv = (uint16_t)((bus_raw >> 3) * 4);

    /*
     * CURRENT 寄存器是有符号数。
     * 当前标定下：寄存器值 / 10 = mA。
     * 如果出现负电流，这里按 0 处理，避免 UI 显示异常。
     */
    current_signed = (int16_t)current_raw;

    if(current_signed < 0)
        data->ma = 0;
    else
        data->ma = (uint16_t)(current_signed / 10);

    /*
     * 当前标定下：POWER 寄存器值 * 2 = mW。
     */
    data->mw = (uint16_t)(power_raw * 2);

    data->online = 1;
    return 1;
}

void Task_INA219Scan(void)
{
    ina219_data_t data;
    uint8_t i;
    uint8_t need_refresh = 0;

    for(i = 0; i < INA219_PORT_NUM; i++)
    {
        uint8_t success = 0;
        uint8_t retry;

        ui_model_usb_set_monitored(i, 1);

        for(retry = 0; retry < 3; retry++)
        {
            if(INA219_ReadPort(i, &data))
            {
                success = 1;
                break;
            }
            Delay_Ms(5);
        }

        if(success)
        {
            const ui_usb_data_t *usb;
            uint16_t limit_ma;

            ui_model_usb_set_measurement(i, data.mv, data.ma, data.mw);
            need_refresh = 1;

            usb = ui_model_get_usb(i);
            limit_ma = (usb != 0) ? usb->limit_ma : 2000;

            if(usb != 0 && usb->enabled && data.ma > limit_ma)
            {
                USBPower_SetEnabled(i, 0);
                ui_model_usb_trip_overload(i);
            }
        }
        else
        {
            ui_model_usb_set_online(i, 0);
            need_refresh = 1;
        }
    }

    while(i < UI_USB_PORT_NUM)
    {
        ui_model_usb_set_monitored(i, 0);
        i++;
    }

    if(need_refresh)
    {
        ui_manager_refresh();
    }
}
