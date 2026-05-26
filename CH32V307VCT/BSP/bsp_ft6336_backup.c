//��Ŵ���оƬ��ҵ���߼�
#include "bsp_ft6336.h"
#include "debug.h"
//I2C
/*********************************************************************
 * @fn      IIC_Init
 *
 * @brief   Initializes the IIC peripheral.
 *
 * @return  none
 */
void IIC_Init(u32 bound, u16 address)
{
    GPIO_InitTypeDef GPIO_InitStructure = {0};
    I2C_InitTypeDef  I2C_InitTSturcture = {0};

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB | RCC_APB2Periph_AFIO, ENABLE);
    GPIO_PinRemapConfig(GPIO_Remap_I2C1, ENABLE);
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_I2C1, ENABLE);
    GPIO_SetBits(GPIOB,GPIO_Pin_8|GPIO_Pin_9);

    I2C_InitTSturcture.I2C_ClockSpeed = bound;
    I2C_InitTSturcture.I2C_Mode = I2C_Mode_I2C;
    I2C_InitTSturcture.I2C_DutyCycle = I2C_DutyCycle_16_9;
    I2C_InitTSturcture.I2C_OwnAddress1 = address;
    I2C_InitTSturcture.I2C_Ack = I2C_Ack_Enable;
    I2C_InitTSturcture.I2C_AcknowledgedAddress = I2C_AcknowledgedAddress_7bit;
    I2C_Init(I2C1, &I2C_InitTSturcture);

    I2C_DMACmd(I2C1, ENABLE);

    I2C_Cmd(I2C1, ENABLE);
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_8;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_OD;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOB, &GPIO_InitStructure);

    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_9;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_OD;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOB, &GPIO_InitStructure);
}

//DMA_RX
void DMA_Rx_Init(DMA_Channel_TypeDef *DMA_CHx, u32 ppadr, u32 memadr, u16 bufsize)
{
    DMA_InitTypeDef DMA_InitStructure = {0};

    RCC_AHBPeriphClockCmd(RCC_AHBPeriph_DMA1, ENABLE);

    DMA_DeInit(DMA_CHx);

    DMA_InitStructure.DMA_PeripheralBaseAddr = ppadr;
    DMA_InitStructure.DMA_MemoryBaseAddr = memadr;
    DMA_InitStructure.DMA_DIR = DMA_DIR_PeripheralSRC;
    DMA_InitStructure.DMA_BufferSize = bufsize;
    DMA_InitStructure.DMA_PeripheralInc = DMA_PeripheralInc_Disable;
    DMA_InitStructure.DMA_MemoryInc = DMA_MemoryInc_Enable;
    DMA_InitStructure.DMA_PeripheralDataSize = DMA_PeripheralDataSize_Byte;
    DMA_InitStructure.DMA_MemoryDataSize = DMA_MemoryDataSize_Byte;
    DMA_InitStructure.DMA_Mode = DMA_Mode_Normal;
    DMA_InitStructure.DMA_Priority = DMA_Priority_High;
    DMA_InitStructure.DMA_M2M = DMA_M2M_Disable;
    DMA_Init(DMA_CHx, &DMA_InitStructure);
}



// 1. ����һ�� DMA ���ջ�����
uint8_t Touch_DMA_Buf[4]; // �洢 0x03-0x06 �Ĵ�����ֵ��XH, XL, YH, YL��

/**
 * @brief ��ʼ�� I2C1 �� DMA1_Channel7 (I2C1_RX)
 */
void FT6336_DMA_Config(void) {
    // ������ʼ�� (���������ص�������ĺ���)
    IIC_Init(400000, 0x00); // 400K ���ʣ�Master ģʽ��ַ����ν

    // ���� DMA ����ͨ��
    // �ο������е� DMA_Rx_Init����ע�������
    // PeripheralBaseAddr -> &I2C1->DATAR
    // MemoryBaseAddr     -> (u32)Touch_DMA_Buf
    // BufferSize         -> 4
    DMA_Rx_Init(DMA1_Channel7, (u32)&I2C1->DATAR, (u32)Touch_DMA_Buf, 4);
    
    // ע�⣺��ʼ���겻Ҫ���� DMA_Cmd������Ҫ�ֶ�����
}
/**
 * @fn      IIC_DMA_Init
 * @brief   ��ʼ��Ӳ�� I2C1 ������� DMA ͨ��
 * @param   bound: I2C ͨ������ (�Ƽ� 400000)
 */
void IIC_DMA_Init(u32 bound)
{
    GPIO_InitTypeDef GPIO_InitStructure = {0};
    I2C_InitTypeDef  I2C_InitTSturcture = {0};
    DMA_InitTypeDef  DMA_InitStructure = {0};

    // --- A. ����ʱ�� ---
    // DMA1 ���� AHB �����ϣ�I2C1 ���� APB1 ������
    RCC_AHBPeriphClockCmd(RCC_AHBPeriph_DMA1, ENABLE);
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB | RCC_APB2Periph_AFIO, ENABLE);
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_I2C1, ENABLE);

    // --- B. ���� GPIO ���� (PB8/PB9 ��ӳ��ģʽ) ---
    // �ܶ� 1.28/1.69 ���Ĵ������ڲ��ߣ��� V307 �ϳ����� PB8/PB9
    GPIO_PinRemapConfig(GPIO_Remap_I2C1, ENABLE); 
    
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_8; // SCL
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_OD; // ���ÿ�©
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOB, &GPIO_InitStructure);

    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_9; // SDA
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_OD;
    GPIO_Init(GPIOB, &GPIO_InitStructure);

    // --- C. ���� I2C1 ���� ---
    I2C_InitTSturcture.I2C_ClockSpeed = bound; // 400KHz
    I2C_InitTSturcture.I2C_Mode = I2C_Mode_I2C;
    I2C_InitTSturcture.I2C_DutyCycle = I2C_DutyCycle_16_9; // 400KHz ֵ 16:9 ռ�ձ�
    I2C_InitTSturcture.I2C_OwnAddress1 = 0x00;
    I2C_InitTSturcture.I2C_Ack = I2C_Ack_Enable;
    I2C_InitTSturcture.I2C_AcknowledgedAddress = I2C_AcknowledgedAddress_7bit;
    I2C_Init(I2C1, &I2C_InitTSturcture);

    // ֤ I2C ͨ·ա (SCL/SDA Ӧ³ 3.3V)
    GPIO_SetBits(GPIOB, GPIO_Pin_8 | GPIO_Pin_9);
    
    // ���� I2C ���� DMA ����
    I2C_DMACmd(I2C1, ENABLE);
    I2C_Cmd(I2C1, ENABLE);

    // --- D. ���� DMA1 ͨ�� 7 (I2C1 ����ר��ͨ��) ---
    DMA_DeInit(DMA1_Channel7);
    DMA_InitStructure.DMA_PeripheralBaseAddr = (u32)&I2C1->DATAR; // Դ��I2C ���ݼĴ���
    DMA_InitStructure.DMA_MemoryBaseAddr = (u32)Touch_DMA_Buf;  // Ŀ�ģ����ǵ�����
    DMA_InitStructure.DMA_DIR = DMA_DIR_PeripheralSRC;         // �������赽�ڴ�
    DMA_InitStructure.DMA_BufferSize = TOUCH_BUF_SIZE;         // ���ȣ�4�ֽ�
    DMA_InitStructure.DMA_PeripheralInc = DMA_PeripheralInc_Disable; // �����ַ�̶�
    DMA_InitStructure.DMA_MemoryInc = DMA_MemoryInc_Enable;    // �ڴ��ַ����
    DMA_InitStructure.DMA_PeripheralDataSize = DMA_PeripheralDataSize_Byte;
    DMA_InitStructure.DMA_MemoryDataSize = DMA_MemoryDataSize_Byte;
    DMA_InitStructure.DMA_Mode = DMA_Mode_Normal;              // ����ģʽ������һ�ιص���װ��
    DMA_InitStructure.DMA_Priority = DMA_Priority_VeryHigh;    // �����������ȼ����
    DMA_InitStructure.DMA_M2M = DMA_M2M_Disable;
    DMA_Init(DMA1_Channel7, &DMA_InitStructure);
}

// /**
//  * @brief �첽����һ�������ȡ�������� CPU��
//  */
// void FT6336_Async_Trigger(void) {
//     // 1. ��� I2C �Ƿ�æµ
//     printf("I2C Start...\r\n"); // ���Ӵ�ӡ
//     if(I2C_GetFlagStatus(I2C1, I2C_FLAG_BUSY)) {
//         printf("I2C Busy!\r\n");
//         return;
//     }
//    // if(I2C_GetFlagStatus(I2C1, I2C_FLAG_BUSY)) return;

//     // 2. ���ͼĴ�����ַ 0x03 (���� FT6336 ��Ҫ��������)
//     I2C_GenerateSTART(I2C1, ENABLE);
//     while(!I2C_CheckEvent(I2C1, I2C_EVENT_MASTER_MODE_SELECT));
//     I2C_Send7bitAddress(I2C1, 0x38 << 1, I2C_Direction_Transmitter);
//     while(!I2C_CheckEvent(I2C1, I2C_EVENT_MASTER_TRANSMITTER_MODE_SELECTED));
//     I2C_SendData(I2C1, 0x03); 
//     while(!I2C_CheckEvent(I2C1, I2C_EVENT_MASTER_BYTE_TRANSMITTED));

//     // 3. ׼�����ղ����� DMA
//     I2C_GenerateSTART(I2C1, ENABLE); // �ظ���ʼ
//     while(!I2C_CheckEvent(I2C1, I2C_EVENT_MASTER_MODE_SELECT));
//     I2C_Send7bitAddress(I2C1, 0x38 << 1, I2C_Direction_Receiver);
//     while(!I2C_CheckEvent(I2C1, I2C_EVENT_MASTER_RECEIVER_MODE_SELECTED));

//     // �ؼ������� DMA�������Զ����˽������� 4 ���ֽ�
//     DMA_Cmd(DMA1_Channel7, ENABLE); 
//     // ���꼴�ߣ�CPU ����Ҫ�ȴ� 4 ���ֽ�����
//     printf("I2C Trigger Success\r\n");
// }

void FT6336_Async_Trigger(void) {
    uint32_t timeout = 0;

    printf("I2C Start...\r\n");

    // 1. ������ʼλ
    I2C_GenerateSTART(I2C1, ENABLE);
    timeout = 0;
    while(!I2C_CheckEvent(I2C1, I2C_EVENT_MASTER_MODE_SELECT)) {
        if(++timeout > 10000) { printf("Error: Start Timeout!\r\n"); return; }
    }

    // 2. ���͵�ַ (0x38 << 1)
    I2C_Send7bitAddress(I2C1, 0x38 << 1, I2C_Direction_Transmitter);
    timeout = 0;
    while(!I2C_CheckEvent(I2C1, I2C_EVENT_MASTER_TRANSMITTER_MODE_SELECTED)) {
        if(++timeout > 10000) { printf("Error: Address ACK Timeout!\r\n"); return; }
    }

    // 3. ���ͼĴ�����ַ 0x03 (����������ʼλ)
    I2C_SendData(I2C1, 0x03);
    timeout = 0;
    while(!I2C_CheckEvent(I2C1, I2C_EVENT_MASTER_BYTE_TRANSMITTED)) {
         if(++timeout > 10000) { printf("Error: Write Reg Timeout!\r\n"); return; }
    }

    // ʣ�µ��ظ���ʼ�� DMA ����...
    printf("I2C Triggered!\r\n");
}