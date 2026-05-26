#include "bsp_st7789.h"

/* ============================================================
 * ST7789 + CH32V307 SPI DMA 驱动
 *
 * 默认使用：
 * SPI1
 * SCK  -> PA5
 * MOSI -> PA7
 * CS   -> PA4
 * DC   -> PA3
 * RST  -> PA2
 * BL   -> PA1
 *
 * 如果你的原理图不是这些脚，只需要改下面的宏。
 * ============================================================ */


/* ================= SPI 引脚配置 ================= */

#define ST7789_SPI                  SPI1
#define ST7789_SPI_CLK              RCC_APB2Periph_SPI1

#define ST7789_SPI_GPIO_PORT        GPIOA
#define ST7789_SPI_GPIO_CLK         RCC_APB2Periph_GPIOA
#define ST7789_SPI_SCK_PIN          GPIO_Pin_5
#define ST7789_SPI_MOSI_PIN         GPIO_Pin_7

/* ================= 控制引脚配置 ================= */

#define ST7789_CS_PORT              GPIOA
#define ST7789_CS_CLK               RCC_APB2Periph_GPIOA
#define ST7789_CS_PIN               GPIO_Pin_4

#define ST7789_DC_PORT              GPIOA
#define ST7789_DC_CLK               RCC_APB2Periph_GPIOA
#define ST7789_DC_PIN               GPIO_Pin_3

#define ST7789_RST_PORT             GPIOA
#define ST7789_RST_CLK              RCC_APB2Periph_GPIOA
#define ST7789_RST_PIN              GPIO_Pin_2

#define ST7789_BL_PORT              GPIOA
#define ST7789_BL_CLK               RCC_APB2Periph_GPIOA
#define ST7789_BL_PIN               GPIO_Pin_1


/* ================= DMA 配置 =================
 * CH32V307 / STM32F1 类似：
 * SPI1_TX 通常对应 DMA1_Channel3
 *
 * 如果你的例程里 SPI1_TX 不是这个通道，请按官方例程修改。
 */
#define ST7789_DMA_CLK              RCC_AHBPeriph_DMA1
#define ST7789_DMA_CHANNEL          DMA1_Channel3
#define ST7789_DMA_FLAG_TC          DMA1_FLAG_TC3


/* ================= ST7789 命令 ================= */

#define ST7789_SWRESET              0x01
#define ST7789_SLPOUT               0x11
#define ST7789_COLMOD               0x3A
#define ST7789_MADCTL               0x36
#define ST7789_CASET                0x2A
#define ST7789_RASET                0x2B
#define ST7789_RAMWR                0x2C
#define ST7789_INVON                0x21
#define ST7789_DISPON               0x29


/* ================= 控制引脚操作 ================= */

#define ST7789_CS_LOW()             GPIO_ResetBits(ST7789_CS_PORT, ST7789_CS_PIN)
#define ST7789_CS_HIGH()            GPIO_SetBits(ST7789_CS_PORT, ST7789_CS_PIN)

#define ST7789_DC_CMD()             GPIO_ResetBits(ST7789_DC_PORT, ST7789_DC_PIN)
#define ST7789_DC_DATA()            GPIO_SetBits(ST7789_DC_PORT, ST7789_DC_PIN)

#define ST7789_RST_LOW()            GPIO_ResetBits(ST7789_RST_PORT, ST7789_RST_PIN)
#define ST7789_RST_HIGH()           GPIO_SetBits(ST7789_RST_PORT, ST7789_RST_PIN)

#define ST7789_BL_ON()              GPIO_SetBits(ST7789_BL_PORT, ST7789_BL_PIN)
#define ST7789_BL_OFF()             GPIO_ResetBits(ST7789_BL_PORT, ST7789_BL_PIN)


/* ============================================================
 * 简单延时
 * 你如果工程里已经有 Delay_Ms，可以直接替换这里。
 * ============================================================ */
static void ST7789_DelayMs(uint32_t ms)
{
    uint32_t i, j;

    for(i = 0; i < ms; i++)
    {
        for(j = 0; j < 8000; j++)
        {
            __NOP();
        }
    }
}


/* ============================================================
 * 等待 SPI 发送完成
 * ============================================================ */
static void ST7789_SPI_WaitIdle(void)
{
    while(SPI_I2S_GetFlagStatus(ST7789_SPI, SPI_I2S_FLAG_TXE) == RESET);
    while(SPI_I2S_GetFlagStatus(ST7789_SPI, SPI_I2S_FLAG_BSY) == SET);
}


/* ============================================================
 * SPI 发送 1 字节，阻塞方式
 * 用于命令、参数等少量数据。
 * 大量像素数据使用 DMA。
 * ============================================================ */
static void ST7789_SPI_SendByte(uint8_t data)
{
    while(SPI_I2S_GetFlagStatus(ST7789_SPI, SPI_I2S_FLAG_TXE) == RESET);
    SPI_I2S_SendData(ST7789_SPI, data);
    while(SPI_I2S_GetFlagStatus(ST7789_SPI, SPI_I2S_FLAG_TXE) == RESET);
}


/* ============================================================
 * 发送命令
 * ============================================================ */
static void ST7789_WriteCommand(uint8_t cmd)
{
    ST7789_CS_LOW();
    ST7789_DC_CMD();

    ST7789_SPI_SendByte(cmd);
    ST7789_SPI_WaitIdle();

    ST7789_CS_HIGH();
}


/* ============================================================
 * 发送 8 位数据
 * ============================================================ */
static void ST7789_WriteData8(uint8_t data)
{
    ST7789_CS_LOW();
    ST7789_DC_DATA();

    ST7789_SPI_SendByte(data);
    ST7789_SPI_WaitIdle();

    ST7789_CS_HIGH();
}


/* ============================================================
 * 发送 16 位数据，高字节在前
 * ST7789 RGB565 要求 high byte first。
 * ============================================================ */
static void ST7789_WriteData16(uint16_t data)
{
    ST7789_CS_LOW();
    ST7789_DC_DATA();

    ST7789_SPI_SendByte(data >> 8);
    ST7789_SPI_SendByte(data & 0xFF);
    ST7789_SPI_WaitIdle();

    ST7789_CS_HIGH();
}


/* ============================================================
 * GPIO 初始化
 * ============================================================ */
static void ST7789_GPIO_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure = {0};

    RCC_APB2PeriphClockCmd(ST7789_SPI_GPIO_CLK |
                           ST7789_CS_CLK |
                           ST7789_DC_CLK |
                           ST7789_RST_CLK |
                           ST7789_BL_CLK |
                           RCC_APB2Periph_AFIO,
                           ENABLE);

    /* SPI SCK / MOSI */
    GPIO_InitStructure.GPIO_Pin = ST7789_SPI_SCK_PIN | ST7789_SPI_MOSI_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(ST7789_SPI_GPIO_PORT, &GPIO_InitStructure);

    /* CS / DC / RST / BL */
    GPIO_InitStructure.GPIO_Pin = ST7789_CS_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(ST7789_CS_PORT, &GPIO_InitStructure);

    GPIO_InitStructure.GPIO_Pin = ST7789_DC_PIN;
    GPIO_Init(ST7789_DC_PORT, &GPIO_InitStructure);

    GPIO_InitStructure.GPIO_Pin = ST7789_RST_PIN;
    GPIO_Init(ST7789_RST_PORT, &GPIO_InitStructure);

    GPIO_InitStructure.GPIO_Pin = ST7789_BL_PIN;
    GPIO_Init(ST7789_BL_PORT, &GPIO_InitStructure);

    ST7789_CS_HIGH();
    ST7789_DC_DATA();
    ST7789_RST_HIGH();
    ST7789_BL_OFF();
}


/* ============================================================
 * SPI1 初始化
 * ============================================================ */
static void ST7789_SPI_Init(void)
{
    SPI_InitTypeDef SPI_InitStructure = {0};

    RCC_APB2PeriphClockCmd(ST7789_SPI_CLK, ENABLE);

    SPI_I2S_DeInit(ST7789_SPI);

    SPI_InitStructure.SPI_Direction = SPI_Direction_1Line_Tx;
    SPI_InitStructure.SPI_Mode = SPI_Mode_Master;
    SPI_InitStructure.SPI_DataSize = SPI_DataSize_8b;

    /* ST7789 常用 SPI Mode 0 */
    SPI_InitStructure.SPI_CPOL = SPI_CPOL_Low;
    SPI_InitStructure.SPI_CPHA = SPI_CPHA_1Edge;

    SPI_InitStructure.SPI_NSS = SPI_NSS_Soft;

    /* 分频越小越快。
     * 如果花屏，先改成 SPI_BaudRatePrescaler_4 或 8。
     */
    SPI_InitStructure.SPI_BaudRatePrescaler = SPI_BaudRatePrescaler_2;

    SPI_InitStructure.SPI_FirstBit = SPI_FirstBit_MSB;
    SPI_InitStructure.SPI_CRCPolynomial = 7;

    SPI_Init(ST7789_SPI, &SPI_InitStructure);
    SPI_Cmd(ST7789_SPI, ENABLE);
}


/* ============================================================
 * DMA 初始化
 * 注意：这里只做基础配置，真正发送前会重新设置地址和长度。
 * ============================================================ */
static void ST7789_DMA_Init(void)
{
    DMA_InitTypeDef DMA_InitStructure = {0};

    RCC_AHBPeriphClockCmd(ST7789_DMA_CLK, ENABLE);

    DMA_DeInit(ST7789_DMA_CHANNEL);

    DMA_InitStructure.DMA_PeripheralBaseAddr = (uint32_t)&ST7789_SPI->DATAR;
    DMA_InitStructure.DMA_MemoryBaseAddr = 0;
    DMA_InitStructure.DMA_DIR = DMA_DIR_PeripheralDST;
    DMA_InitStructure.DMA_BufferSize = 0;

    DMA_InitStructure.DMA_PeripheralInc = DMA_PeripheralInc_Disable;
    DMA_InitStructure.DMA_MemoryInc = DMA_MemoryInc_Enable;

    DMA_InitStructure.DMA_PeripheralDataSize = DMA_PeripheralDataSize_Byte;
    DMA_InitStructure.DMA_MemoryDataSize = DMA_MemoryDataSize_Byte;

    DMA_InitStructure.DMA_Mode = DMA_Mode_Normal;
    DMA_InitStructure.DMA_Priority = DMA_Priority_High;
    DMA_InitStructure.DMA_M2M = DMA_M2M_Disable;

    DMA_Init(ST7789_DMA_CHANNEL, &DMA_InitStructure);

    SPI_I2S_DMACmd(ST7789_SPI, SPI_I2S_DMAReq_Tx, ENABLE);
}


/* ============================================================
 * DMA 发送字节流
 * 这个函数会等待 DMA 发送完成。
 * ============================================================ */
static void ST7789_DMA_Send(const uint8_t *data, uint32_t len)
{
    if(len == 0)
    {
        return;
    }

    ST7789_DMA_CHANNEL->CFGR &= (uint16_t)(~DMA_CFGR1_EN);

    DMA_ClearFlag(ST7789_DMA_FLAG_TC);

    ST7789_DMA_CHANNEL->MADDR = (uint32_t)data;
    ST7789_DMA_CHANNEL->CNTR = len;

    ST7789_DMA_CHANNEL->CFGR |= DMA_CFGR1_EN;

    while(DMA_GetFlagStatus(ST7789_DMA_FLAG_TC) == RESET);

    ST7789_DMA_CHANNEL->CFGR &= (uint16_t)(~DMA_CFGR1_EN);

    ST7789_SPI_WaitIdle();
}


/* ============================================================
 * 等待 DMA 空闲
 * ============================================================ */
void ST7789_WaitDMA(void)
{
    while(DMA_GetFlagStatus(ST7789_DMA_FLAG_TC) == RESET);
    ST7789_SPI_WaitIdle();
}


/* ============================================================
 * 设置显示窗口
 * 后续写入的像素数据会填充这个区域。
 * ============================================================ */
void ST7789_SetWindow(uint16_t x0,
                      uint16_t y0,
                      uint16_t x1,
                      uint16_t y1)
{
    ST7789_WriteCommand(ST7789_CASET);
    ST7789_WriteData16(x0);
    ST7789_WriteData16(x1);

    ST7789_WriteCommand(ST7789_RASET);
    ST7789_WriteData16(y0);
    ST7789_WriteData16(y1);

    ST7789_WriteCommand(ST7789_RAMWR);
}


/* ============================================================
 * ST7789 初始化序列
 * ============================================================ */
void ST7789_Init(void)
{
    ST7789_GPIO_Init();
    ST7789_SPI_Init();
    ST7789_DMA_Init();

    /* 硬件复位 */
    ST7789_RST_LOW();
    ST7789_DelayMs(50);
    ST7789_RST_HIGH();
    ST7789_DelayMs(120);

    /* 软件复位 */
    ST7789_WriteCommand(ST7789_SWRESET);
    ST7789_DelayMs(120);

    /* 退出睡眠 */
    ST7789_WriteCommand(ST7789_SLPOUT);
    ST7789_DelayMs(120);

    /* 像素格式：RGB565，16bit */
    ST7789_WriteCommand(ST7789_COLMOD);
    ST7789_WriteData8(0x55);
    ST7789_DelayMs(10);

    /* 显示方向
     *
     * 0x00：竖屏
     * 0x60：横屏，常用
     * 0xC0 / 0xA0：不同方向翻转
     *
     * 如果触摸坐标和显示方向不一致，后面 FT6336 坐标也要对应映射。
     */
    ST7789_WriteCommand(ST7789_MADCTL);
    ST7789_WriteData8(0x60);

    /* 开启颜色反转
     * 很多 ST7789 屏幕需要 INVON，否则颜色会反。
     * 如果颜色异常，可以注释掉这一句试试。
     */
    ST7789_WriteCommand(ST7789_INVON);

    /* 开显示 */
    ST7789_WriteCommand(ST7789_DISPON);
    ST7789_DelayMs(50);

    ST7789_BL_ON();

    ST7789_FillScreen(ST7789_BLACK);
}


/* ============================================================
 * 背光控制
 * ============================================================ */
void ST7789_SetBacklight(uint8_t on)
{
    if(on)
    {
        ST7789_BL_ON();
    }
    else
    {
        ST7789_BL_OFF();
    }
}


/* ============================================================
 * 填充矩形
 * 使用小缓存 + DMA 分批发送，避免占用大量 RAM。
 * ============================================================ */
void ST7789_FillRect(uint16_t x,
                     uint16_t y,
                     uint16_t w,
                     uint16_t h,
                     uint16_t color)
{
    uint32_t pixels;
    uint32_t send_pixels;
    uint32_t i;

    /* 每次最多发送 512 个像素 = 1024 字节 */
    static uint8_t color_buf[1024];

    if(x >= ST7789_WIDTH || y >= ST7789_HEIGHT)
    {
        return;
    }

    if((x + w) > ST7789_WIDTH)
    {
        w = ST7789_WIDTH - x;
    }

    if((y + h) > ST7789_HEIGHT)
    {
        h = ST7789_HEIGHT - y;
    }

    for(i = 0; i < sizeof(color_buf); i += 2)
    {
        color_buf[i] = color >> 8;
        color_buf[i + 1] = color & 0xFF;
    }

    ST7789_SetWindow(x, y, x + w - 1, y + h - 1);

    pixels = (uint32_t)w * h;

    ST7789_CS_LOW();
    ST7789_DC_DATA();

    while(pixels)
    {
        if(pixels > 512)
        {
            send_pixels = 512;
        }
        else
        {
            send_pixels = pixels;
        }

        ST7789_DMA_Send(color_buf, send_pixels * 2);
        pixels -= send_pixels;
    }

    ST7789_CS_HIGH();
}


/* ============================================================
 * 填充全屏
 * ============================================================ */
void ST7789_FillScreen(uint16_t color)
{
    ST7789_FillRect(0, 0, ST7789_WIDTH, ST7789_HEIGHT, color);
}


/* ============================================================
 * 绘制 RGB565 图像数据
 *
 * 重点：
 * ST7789 要求 RGB565 高字节在前。
 *
 * 如果 LVGL 显示颜色异常，需要在 lv_conf.h 里设置：
 *
 * #define LV_COLOR_16_SWAP 1
 *
 * 或者你需要在这里做字节交换。
 * 为了速度，这里默认不交换，直接 DMA 发送。
 * ============================================================ */
void ST7789_DrawRGB565(uint16_t x,
                       uint16_t y,
                       uint16_t w,
                       uint16_t h,
                       const uint16_t *color)
{
    uint32_t size;

    if(color == 0)
    {
        return;
    }

    if(x >= ST7789_WIDTH || y >= ST7789_HEIGHT)
    {
        return;
    }

    if((x + w) > ST7789_WIDTH)
    {
        w = ST7789_WIDTH - x;
    }

    if((y + h) > ST7789_HEIGHT)
    {
        h = ST7789_HEIGHT - y;
    }

    size = (uint32_t)w * h * 2;

    ST7789_SetWindow(x, y, x + w - 1, y + h - 1);

    ST7789_CS_LOW();
    ST7789_DC_DATA();

    ST7789_DMA_Send((const uint8_t *)color, size);

    ST7789_CS_HIGH();
}