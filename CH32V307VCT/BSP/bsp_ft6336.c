// #include "bsp_ft6336.h"
// #include <stdio.h>

// // CH32V307 标准外设库
// // FT6336
// // I2C1
// // INT中断标志 + 主循环/LVGL读取


// /* 软件I2C延时，粗略即可 */
// static void I2C_Delay(void)
// {
//     for(volatile uint8_t i=0;i<30;i++);
// }

// /* 设置SCL/SDA高低 */
// #define SCL_H() GPIO_SetBits(FT6336_SCL_PORT, FT6336_SCL_PIN)
// #define SCL_L() GPIO_ResetBits(FT6336_SCL_PORT, FT6336_SCL_PIN)
// #define SDA_H() GPIO_SetBits(FT6336_SDA_PORT, FT6336_SDA_PIN)
// #define SDA_L() GPIO_ResetBits(FT6336_SDA_PORT, FT6336_SDA_PIN)
// #define SDA_READ() GPIO_ReadInputDataBit(FT6336_SDA_PORT, FT6336_SDA_PIN)

// /* 软件I2C初始化GPIO */
// static void SoftI2C_Init(void)
// {
//     GPIO_InitTypeDef GPIO_InitStructure = {0};
//     RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);

//     GPIO_InitStructure.GPIO_Pin = FT6336_SCL_PIN | FT6336_SDA_PIN;
//     GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
//     GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
//     GPIO_Init(FT6336_SCL_PORT, &GPIO_InitStructure);

//     SCL_H();
//     SDA_H();
// }

// /* I2C Start/Stop */
// static void SoftI2C_Start(void)
// {
//     SDA_H(); SCL_H(); I2C_Delay();
//     SDA_L(); I2C_Delay();
//     SCL_L(); I2C_Delay();
// }

// static void SoftI2C_Stop(void)
// {
//     SDA_L(); SCL_H(); I2C_Delay();
//     SDA_H(); I2C_Delay();
// }

// /* ACK/NACK */
// static uint8_t SoftI2C_WaitAck(void)
// {
//     uint8_t ack;
//     SDA_H();
//     SCL_H(); I2C_Delay();
//     ack = SDA_READ();
//     SCL_L(); I2C_Delay();
//     return ack; // 0=ACK, 1=NACK
// }

// static void SoftI2C_Ack(void)
// {
//     SDA_L();
//     SCL_H(); I2C_Delay();
//     SCL_L(); I2C_Delay();
//     SDA_H();
// }

// static void SoftI2C_NAck(void)
// {
//     SDA_H();
//     SCL_H(); I2C_Delay();
//     SCL_L(); I2C_Delay();
// }

// /* 写一个字节 */
// static void SoftI2C_WriteByte(uint8_t byte)
// {
//     for(uint8_t i=0;i<8;i++)
//     {
//         if(byte & 0x80) SDA_H(); else SDA_L();
//         byte <<= 1;
//         SCL_H(); I2C_Delay();
//         SCL_L(); I2C_Delay();
//     }
// }

// /* 读一个字节 */
// static uint8_t SoftI2C_ReadByte(uint8_t ack)
// {
//     uint8_t i, byte = 0;
//     SDA_H(); // release
//     for(i=0;i<8;i++)
//     {
//         byte <<= 1;
//         SCL_H(); I2C_Delay();
//         if(SDA_READ()) byte |= 0x01;
//         SCL_L(); I2C_Delay();
//     }
//     if(ack) SoftI2C_Ack(); else SoftI2C_NAck();
//     return byte;
// }

// /* 软件I2C封装写/读 */
// uint8_t FT6336_I2C_WriteByte(uint8_t addr, uint8_t reg, uint8_t data)
// {
//     SoftI2C_Start();
//     SoftI2C_WriteByte(addr << 1 | 0); // 写
//     if(SoftI2C_WaitAck()) { SoftI2C_Stop(); return 1; }
//     SoftI2C_WriteByte(reg);
//     if(SoftI2C_WaitAck()) { SoftI2C_Stop(); return 2; }
//     SoftI2C_WriteByte(data);
//     if(SoftI2C_WaitAck()) { SoftI2C_Stop(); return 3; }
//     SoftI2C_Stop();
//     return 0;
// }

// uint8_t FT6336_I2C_ReadBytes(uint8_t addr, uint8_t reg, uint8_t *buf, uint8_t len)
// {
//     SoftI2C_Start();
//     SoftI2C_WriteByte(addr << 1 | 0); // 写入寄存器地址
//     if(SoftI2C_WaitAck()) { SoftI2C_Stop(); return 1; }
//     SoftI2C_WriteByte(reg);
//     if(SoftI2C_WaitAck()) { SoftI2C_Stop(); return 2; }

//     SoftI2C_Start();
//     SoftI2C_WriteByte(addr << 1 | 1); // 读
//     if(SoftI2C_WaitAck()) { SoftI2C_Stop(); return 3; }

//     for(uint8_t i=0;i<len;i++)
//     {
//         if(i==len-1) buf[i] = SoftI2C_ReadByte(0);
//         else buf[i] = SoftI2C_ReadByte(1);
//     }

//     SoftI2C_Stop();
//     return 0;
// }

// /* FT6336 Reset */
// void FT6336_Reset(void)
// {
//     GPIO_InitTypeDef GPIO_InitStructure = {0};
//     RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);

//     /* RST输出 */
//     GPIO_InitStructure.GPIO_Pin = FT6336_RST_PIN;
//     GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
//     GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
//     GPIO_Init(FT6336_RST_PORT, &GPIO_InitStructure);

//     GPIO_ResetBits(FT6336_RST_PORT, FT6336_RST_PIN);
//     for(volatile uint32_t i=0;i<50000;i++);
//     GPIO_SetBits(FT6336_RST_PORT, FT6336_RST_PIN);
//     for(volatile uint32_t i=0;i<50000;i++);
// }

// /* FT6336初始化 */
// void FT6336_Init(void)
// {
//     GPIO_InitTypeDef GPIO_InitStructure = {0};
//     RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);

//     /* INT输入 */
//     GPIO_InitStructure.GPIO_Pin = FT6336_INT_PIN;
//     GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
//     GPIO_Init(FT6336_INT_PORT, &GPIO_InitStructure);

//     /* 软件I2C初始化 */
//     SoftI2C_Init();

//     /* 复位 */
//     FT6336_Reset();

//     /* 读取ID测试 */
//     uint8_t id = 0;
//     FT6336_I2C_ReadBytes(0x38, FT6336_REG_CHIP_ID, &id, 1);
//     printf("FT6336 Chip ID: 0x%02X\r\n", id);
// }

// /* FT6336 触摸点数据寄存器 */
// #define FT6336_REG_TD_STATUS   0x02
// #define FT6336_REG_XH          0x03
// #define FT6336_REG_XL          0x04
// #define FT6336_REG_YH          0x05
// #define FT6336_REG_YL          0x06

// /* 读取触摸点，返回1表示有触摸，0表示无触摸 */
// uint8_t FT6336_ReadTouch(uint16_t *x, uint16_t *y)
// {
//     uint8_t td_status = 0;
//     uint8_t data[4];

//     if(FT6336_I2C_ReadBytes(0x38, FT6336_REG_TD_STATUS, &td_status, 1))
//         return 0; // I2C读取失败

//     if((td_status & 0x0F) == 0)
//         return 0; // 没有触摸点

//     // 读取第一个触摸点坐标
//     if(FT6336_I2C_ReadBytes(0x38, FT6336_REG_XH, data, 4))
//         return 0; // 读取失败

//     /* 数据解析 */
//     *x = ((data[0] & 0x0F) << 8) | data[1];
//     *y = ((data[2] & 0x0F) << 8) | data[3];

//     return 1; // 有有效触摸
// }


#include "ch32v30x_gpio.h"
#include "stdio.h"
#include "bsp_ft6336.h"

// 延时函数
static void DelayMs(volatile uint32_t ms)
{
    for(uint32_t i=0;i<ms;i++)
        for(volatile uint32_t j=0;j<8000;j++);
}

/* 软件I2C延时 */
static void I2C_Delay(void)
{
    for(volatile uint8_t i=0;i<50;i++);
}

/* 软件I2C引脚操作 */
#define SCL_H() GPIO_SetBits(FT6336_SCL_PORT, FT6336_SCL_PIN)
#define SCL_L() GPIO_ResetBits(FT6336_SCL_PORT, FT6336_SCL_PIN)
#define SDA_H() GPIO_SetBits(FT6336_SDA_PORT, FT6336_SDA_PIN)
#define SDA_L() GPIO_ResetBits(FT6336_SDA_PORT, FT6336_SDA_PIN)
#define SDA_READ() GPIO_ReadInputDataBit(FT6336_SDA_PORT, FT6336_SDA_PIN)

/* 软件I2C初始化 */
 void SoftI2C_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure = {0};
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);

    GPIO_InitStructure.GPIO_Pin = FT6336_SCL_PIN | FT6336_SDA_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_OD;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(FT6336_SCL_PORT, &GPIO_InitStructure);

    SCL_H();
    SDA_H();
}

/* I2C Start/Stop */
static void SoftI2C_Start(void)
{
    SDA_H(); SCL_H(); I2C_Delay();
    SDA_L(); I2C_Delay();
    SCL_L(); I2C_Delay();
}
static void SoftI2C_Stop(void)
{
    SDA_L(); SCL_H(); I2C_Delay();
    SDA_H(); I2C_Delay();
}

/* ACK/NACK */
static uint8_t SoftI2C_WaitAck(void)
{
    uint8_t ack;
    SDA_H();
    SCL_H(); I2C_Delay();
    ack = SDA_READ();
    SCL_L(); I2C_Delay();
    return ack; // 0=ACK
}
static void SoftI2C_Ack(void){ SDA_L(); SCL_H(); I2C_Delay(); SCL_L(); I2C_Delay(); SDA_H(); }
static void SoftI2C_NAck(void){ SDA_H(); SCL_H(); I2C_Delay(); SCL_L(); I2C_Delay(); }

/* 写/读字节 */
static void SoftI2C_WriteByte(uint8_t byte)
{
    for(uint8_t i=0;i<8;i++)
    {
        if(byte & 0x80) SDA_H(); else SDA_L();
        byte <<= 1;
        SCL_H(); I2C_Delay();
        SCL_L(); I2C_Delay();
    }
}
static uint8_t SoftI2C_ReadByte(uint8_t ack)
{
    uint8_t byte=0;
    SDA_H();
    for(uint8_t i=0;i<8;i++)
    {
        byte <<= 1;
        SCL_H(); I2C_Delay();
        if(SDA_READ()) byte |= 0x01;
        SCL_L(); I2C_Delay();
    }
    if(ack) SoftI2C_Ack(); else SoftI2C_NAck();
    return byte;
}

/* 软件I2C写/读封装 */
uint8_t FT6336_I2C_WriteByte(uint8_t addr, uint8_t reg, uint8_t data)
{
    SoftI2C_Start();
    SoftI2C_WriteByte(addr << 1 | 0);
    if(SoftI2C_WaitAck()) { SoftI2C_Stop(); return 1; }
    SoftI2C_WriteByte(reg);
    if(SoftI2C_WaitAck()) { SoftI2C_Stop(); return 2; }
    SoftI2C_WriteByte(data);
    if(SoftI2C_WaitAck()) { SoftI2C_Stop(); return 3; }
    SoftI2C_Stop();
    return 0;
}
uint8_t FT6336_I2C_ReadBytes(uint8_t addr, uint8_t reg, uint8_t *buf, uint8_t len)
{
    SoftI2C_Start();
    SoftI2C_WriteByte(addr << 1 | 0);
    if(SoftI2C_WaitAck()) { SoftI2C_Stop(); return 1; }
    SoftI2C_WriteByte(reg);
    if(SoftI2C_WaitAck()) { SoftI2C_Stop(); return 2; }

    SoftI2C_Start();
    SoftI2C_WriteByte(addr << 1 | 1);
    if(SoftI2C_WaitAck()) { SoftI2C_Stop(); return 3; }

    for(uint8_t i=0;i<len;i++)
        buf[i] = SoftI2C_ReadByte(i<len-1?1:0);

    SoftI2C_Stop();
    return 0;
}

/* FT6336 Reset */
void FT6336_Reset(void)
{
    GPIO_InitTypeDef GPIO_InitStructure = {0};
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);
    GPIO_InitStructure.GPIO_Pin = FT6336_RST_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(FT6336_RST_PORT, &GPIO_InitStructure);

    GPIO_ResetBits(FT6336_RST_PORT, FT6336_RST_PIN);
    DelayMs(20);        // 拉低5ms
    GPIO_SetBits(FT6336_RST_PORT, FT6336_RST_PIN);
    DelayMs(300);      // 等待芯片上电稳定
}

/* 软件I2C扫描函数 */
void FT6336_I2C_Scan(void)
{
    uint8_t addr;
    uint8_t buf;
    printf("I2C Scan Start...\r\n");
    for(addr=1;addr<127;addr++)
    {
        if(FT6336_I2C_ReadBytes(addr, 0x00, &buf,1) == 0)
            printf("I2C device found at 0x%02X\r\n", addr);
    }
    printf("I2C Scan End\r\n");
}

/* 读取FT6336 Chip ID */
uint8_t FT6336_ReadID(void)
{
    uint8_t id=0;
    FT6336_I2C_ReadBytes(0x38, 0xA3, &id,1);
    return id;
}

/* 读取触摸点 */
uint8_t FT6336_ReadTouch(uint16_t *x, uint16_t *y)
{
    uint8_t td_status = 0;
    uint8_t data[4] = {0};

    uint16_t raw_x = 0;
    uint16_t raw_y = 0;

    uint16_t tx = 0;
    uint16_t ty = 0;

    /* 读取触摸点数量 */
    if(FT6336_I2C_ReadBytes(0x38, 0x02, &td_status, 1) != 0)
    {
        return 0;
    }

    td_status &= 0x0F;

    if(td_status == 0)
    {
        return 0;
    }

    if(td_status > 2)
    {
        return 0;
    }

    /* 读取第一个触摸点坐标 */
    if(FT6336_I2C_ReadBytes(0x38, 0x03, data, 4) != 0)
    {
        return 0;
    }

    raw_x = ((data[0] & 0x0F) << 8) | data[1];
    raw_y = ((data[2] & 0x0F) << 8) | data[3];

    /*
     * 触摸原始坐标通常是竖屏 240x320
     * 当前 LCD/LVGL 使用横屏 320x240
     *
     * 如果点左上角不对，下面这个映射需要换方案
     */
    tx = raw_y;
    ty = 239 - raw_x;

    if(tx > 319) tx = 319;
    if(ty > 239) ty = 239;

    *x = tx;
    *y = ty;

    return 1;
}

/* FT6336初始化总入口 */
void FT6336_Init(void)
{
    SoftI2C_Init(); 
    FT6336_Reset();
   

    uint8_t id = FT6336_ReadID();
    printf("FT6336 Chip ID: 0x%02X\r\n", id);
}


void FT6336_Pin_Test(void)
{
    GPIO_InitTypeDef GPIO_InitStructure = {0};

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);

    /* PB6/PB7：I2C空闲上拉 */
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_6 | GPIO_Pin_7;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_Init(GPIOB, &GPIO_InitStructure);

    /* PB9：RST必须输出高 */
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_9;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOB, &GPIO_InitStructure);
    GPIO_SetBits(GPIOB, GPIO_Pin_9);

    /* PB8：INT输入上拉 */
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_8;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_Init(GPIOB, &GPIO_InitStructure);
}