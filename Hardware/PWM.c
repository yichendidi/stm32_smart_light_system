#include "stm32f10x.h"                  // Device header
#include "PWM.h"

/* PWM 参数：占空比分辨率 0~100（ARR=99） */
#define PWM_ARR                 (100 - 1)
#define PWM_PSC                 (720 - 1)   /* 假设 TIMxCLK=72MHz，则 PWM≈1kHz */

/* 保存每个分区的“期望亮度”（开灯时恢复用），单位：0~100% */
static uint8_t PWM_ZoneBrightness[3] = {0, 0, 0};

static uint8_t PWM_IsValidZone(uint8_t zone)
{
	return (zone >= 1) && (zone <= 3);
}

static uint16_t PWM_PercentToCompare(uint8_t brightness_percent)
{
	if (brightness_percent > 100)
	{
		brightness_percent = 100;
	}
	/* ARR=99 -> CCR 范围 0~100，100% 对应 CCR=100 */
	return (uint16_t)brightness_percent;
}

static void PWM_ApplyCompare(uint8_t zone, uint16_t compare)
{
	switch (zone)
	{
		case 1: TIM_SetCompare1(TIM3, compare); break;
		case 2: TIM_SetCompare2(TIM3, compare); break;
		case 3: TIM_SetCompare3(TIM3, compare); break;
		default: break;
	}
}

/**
  * 函    数：PWM初始化
  * 参    数：无
  * 返 回 值：无
  */
void PWM_Init(void)
{
	/*开启时钟*/
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM3, ENABLE);			//开启TIM3时钟
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);			//开启GPIOA时钟（PA6/PA7）
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);			//开启GPIOB时钟（PB0）
	
	/*GPIO初始化*/
	GPIO_InitTypeDef GPIO_InitStructure;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_6 | GPIO_Pin_7;
	GPIO_Init(GPIOA, &GPIO_InitStructure);							//PA6/PA7：TIM3_CH1/CH2

	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_0;
	GPIO_Init(GPIOB, &GPIO_InitStructure);							//PB0：TIM3_CH3
	
	/*配置时钟源*/
	TIM_InternalClockConfig(TIM3);		//选择TIM3为内部时钟
	
	/*时基单元初始化*/
	TIM_TimeBaseInitTypeDef TIM_TimeBaseInitStructure;				//定义结构体变量
	TIM_TimeBaseInitStructure.TIM_ClockDivision = TIM_CKD_DIV1;     //时钟分频，选择不分频，此参数用于配置滤波器时钟，不影响时基单元功能
	TIM_TimeBaseInitStructure.TIM_CounterMode = TIM_CounterMode_Up; //计数器模式，选择向上计数
	TIM_TimeBaseInitStructure.TIM_Period = PWM_ARR;					//ARR=99 -> 0~100% 亮度映射
	TIM_TimeBaseInitStructure.TIM_Prescaler = PWM_PSC;				//PSC
	TIM_TimeBaseInitStructure.TIM_RepetitionCounter = 0;            //重复计数器，高级定时器才会用到
	TIM_TimeBaseInit(TIM3, &TIM_TimeBaseInitStructure);             //配置TIM3时基
	
	/*输出比较初始化*/
	TIM_OCInitTypeDef TIM_OCInitStructure;							//定义结构体变量
	TIM_OCStructInit(&TIM_OCInitStructure);							//结构体初始化，若结构体没有完整赋值
																	//则最好执行此函数，给结构体所有成员都赋一个默认值
																	//避免结构体初值不确定的问题
	TIM_OCInitStructure.TIM_OCMode = TIM_OCMode_PWM1;				//输出比较模式，选择PWM模式1
	TIM_OCInitStructure.TIM_OCPolarity = TIM_OCPolarity_High;		//输出极性，选择为高，若选择极性为低，则输出高低电平取反
	TIM_OCInitStructure.TIM_OutputState = TIM_OutputState_Enable;	//输出使能
	TIM_OCInitStructure.TIM_Pulse = 0;								//初始的CCR值
	TIM_OC1Init(TIM3, &TIM_OCInitStructure);						//TIM3_CH1
	TIM_OC2Init(TIM3, &TIM_OCInitStructure);						//TIM3_CH2
	TIM_OC3Init(TIM3, &TIM_OCInitStructure);						//TIM3_CH3
	
	/*TIM使能*/
	TIM_Cmd(TIM3, ENABLE);			//使能TIM3
}

void PWM_SetZoneBrightness(uint8_t zone, uint8_t brightness_percent)
{
	if (!PWM_IsValidZone(zone))
	{
		return;
	}
	if (brightness_percent > 100)
	{
		brightness_percent = 100;
	}

	PWM_ZoneBrightness[zone - 1] = brightness_percent;
	PWM_ApplyCompare(zone, PWM_PercentToCompare(brightness_percent));
}

uint8_t PWM_GetZoneBrightness(uint8_t zone)
{
	if (!PWM_IsValidZone(zone))
	{
		return 0;
	}
	return PWM_ZoneBrightness[zone - 1];
}

void PWM_ZoneOn(uint8_t zone)
{
	if (!PWM_IsValidZone(zone))
	{
		return;
	}
	PWM_ApplyCompare(zone, PWM_PercentToCompare(PWM_ZoneBrightness[zone - 1]));
}

void PWM_ZoneOff(uint8_t zone)
{
	if (!PWM_IsValidZone(zone))
	{
		return;
	}
	PWM_ApplyCompare(zone, 0);
}
