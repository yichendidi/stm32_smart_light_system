#include "stm32f10x.h"                  // Device header
#include "PIR.h"

/* README 引脚分配 */
#define PIR1_GPIO      GPIOA
#define PIR1_PIN       GPIO_Pin_11
#define PIR2_GPIO      GPIOB
#define PIR2_PIN       GPIO_Pin_10
#define PIR3_GPIO      GPIOB
#define PIR3_PIN       GPIO_Pin_11

static uint8_t PIR_IsValidZone(uint8_t zone)
{
	return (zone >= 1) && (zone <= 3);
}

void PIR_Init(void)
{
	/* 开启时钟：PA11 + PB10/PB11 */
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);

	/* GPIO 初始化：上拉输入（默认 1，低电平有效） */
	GPIO_InitTypeDef GPIO_InitStructure;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
	// GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;	

	GPIO_InitStructure.GPIO_Pin = PIR1_PIN;
	GPIO_Init(PIR1_GPIO, &GPIO_InitStructure);

	GPIO_InitStructure.GPIO_Pin = PIR2_PIN | PIR3_PIN;
	GPIO_Init(PIR2_GPIO, &GPIO_InitStructure);
}

uint8_t PIR_Read(uint8_t zone)
{
	if (!PIR_IsValidZone(zone))
	{
		return 0;
	}

	/* 当前电路为“低电平有效”：读到 0 表示有人，读到 1 表示无人 */
	switch (zone)
	{
		case 1: return (uint8_t)(!GPIO_ReadInputDataBit(PIR1_GPIO, PIR1_PIN));
		case 2: return (uint8_t)(!GPIO_ReadInputDataBit(PIR2_GPIO, PIR2_PIN));
		case 3: return (uint8_t)(!GPIO_ReadInputDataBit(PIR3_GPIO, PIR3_PIN));
		default: return 0;
	}
}

uint8_t PIR_ReadAll(void)
{
	uint8_t b0 = PIR_Read(1);
	uint8_t b1 = PIR_Read(2);
	uint8_t b2 = PIR_Read(3);
	return (uint8_t)((b0 << 0) | (b1 << 1) | (b2 << 2));
}

