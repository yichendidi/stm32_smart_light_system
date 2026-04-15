#include "stm32f10x.h"                  // Device header
#include "AD.h"

/* 断路检测：每分区的连续计数（软件去抖） */
static uint8_t AD_OcAssertCnt[3] = {0, 0, 0};
static uint8_t AD_OcClearCnt[3]  = {0, 0, 0};
static uint8_t AD_OcState[3]     = {0, 0, 0}; /* 0 正常，1 断路/异常 */

/**
  * 函    数：1~3 合法性判断（内部使用）
  * 参    数：x 待判断的编号
  * 返 回 值：1 表示合法（1~3），0 表示非法
  */
static uint8_t AD_IsValidIndex3(uint8_t x)
{
	return (x >= 1) && (x <= 3);
}

/**
  * 函    数：AD初始化
  * 参    数：无
  * 返 回 值：无
  */
void AD_Init(void)
{
	/*开启时钟*/
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_ADC1, ENABLE);	//开启ADC1的时钟
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);	//开启GPIOA的时钟
	
	/*设置ADC时钟*/
	RCC_ADCCLKConfig(RCC_PCLK2_Div6);						//选择时钟6分频，ADCCLK = 72MHz / 6 = 12MHz
	
	/*GPIO初始化*/
	GPIO_InitTypeDef GPIO_InitStructure;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AIN;
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_0 | GPIO_Pin_1 | GPIO_Pin_2 |
	                              GPIO_Pin_3 | GPIO_Pin_4 | GPIO_Pin_5;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOA, &GPIO_InitStructure);					//将PA0~PA5初始化为模拟输入
	
	/*不在此处配置规则组序列，而是在每次AD转换前配置，这样可以灵活更改AD转换的通道*/
	
	/*ADC初始化*/
	ADC_InitTypeDef ADC_InitStructure;						//定义结构体变量
	ADC_InitStructure.ADC_Mode = ADC_Mode_Independent;		//模式，选择独立模式，即单独使用ADC1
	ADC_InitStructure.ADC_DataAlign = ADC_DataAlign_Right;	//数据对齐，选择右对齐
	ADC_InitStructure.ADC_ExternalTrigConv = ADC_ExternalTrigConv_None;	//外部触发，使用软件触发，不需要外部触发
	ADC_InitStructure.ADC_ContinuousConvMode = DISABLE;		//连续转换，失能，每转换一次规则组序列后停止
	ADC_InitStructure.ADC_ScanConvMode = DISABLE;			//扫描模式，失能，只转换规则组的序列1这一个位置
	ADC_InitStructure.ADC_NbrOfChannel = 1;					//通道数，为1，仅在扫描模式下，才需要指定大于1的数，在非扫描模式下，只能是1
	ADC_Init(ADC1, &ADC_InitStructure);						//将结构体变量交给ADC_Init，配置ADC1
	
	/*ADC使能*/
	ADC_Cmd(ADC1, ENABLE);									//使能ADC1，ADC开始运行
	
	/*ADC校准*/
	ADC_ResetCalibration(ADC1);								//固定流程，内部有电路会自动执行校准
	while (ADC_GetResetCalibrationStatus(ADC1) == SET);
	ADC_StartCalibration(ADC1);
	while (ADC_GetCalibrationStatus(ADC1) == SET);
}

/**
  * 函    数：获取AD转换的值
  * 参    数：ADC_Channel 指定AD转换的通道（库函数定义的 ADC_Channel_x）
  * 返 回 值：AD转换的值，范围：0~4095
  *
  * 注意事项：
  * - 本函数为“阻塞式读取”：会等待 EOC 置位后再返回
  * - 每次读取前都会调用 ADC_RegularChannelConfig() 重新配置规则组序列 1
  * - 采样时间固定为 ADC_SampleTime_55Cycles5（若信号源阻抗较大可适当增大采样时间）
  */
uint16_t AD_GetValue(uint8_t ADC_Channel)
{
	ADC_RegularChannelConfig(ADC1, ADC_Channel, 1, ADC_SampleTime_55Cycles5);	//在每次转换前，根据函数形参灵活更改规则组的通道1
	ADC_SoftwareStartConvCmd(ADC1, ENABLE);					//软件触发AD转换一次
	while (ADC_GetFlagStatus(ADC1, ADC_FLAG_EOC) == RESET);	//等待EOC标志位，即等待AD转换结束
	return ADC_GetConversionValue(ADC1);					//读数据寄存器，得到AD转换的结果
}

/**
  * 函    数：获取光敏传感器 ADC 值
  * 参    数：index 光敏编号，范围 1~3（对应 ADC1_IN0/1/2）
  * 返 回 值：ADC 值（0~4095）；index 非法时返回 0
  */
uint16_t AD_GetLightValue(uint8_t index)
{
	if (!AD_IsValidIndex3(index))
	{
		return 0;
	}
	/* 光敏：index=1/2/3 -> ADC1_IN0/1/2 */
	return AD_GetValue((uint8_t)(ADC_Channel_0 + (index - 1)));
}

/**
  * 函    数：获取断路检测 ADC 值
  * 参    数：zone 分区编号，范围 1~3（对应 ADC1_IN3/4/5）
  * 返 回 值：ADC 值（0~4095）；zone 非法时返回 0
  */
uint16_t AD_GetDetectValue(uint8_t zone)
{
	if (!AD_IsValidIndex3(zone))
	{
		return 0;
	}
	/* 断路检测：zone=1/2/3 -> ADC1_IN3/4/5 */
	return AD_GetValue((uint8_t)(ADC_Channel_3 + (zone - 1)));
}

/**
  * 函    数：断路检测判定状态机更新
  * 参    数：
  * - zone                 分区编号，范围 1~3
  * - lamp_on              当前灯开关状态（1=开灯，0=关灯）
  * - brightness_percent   当前亮度百分比（0~100）
  * - detect_adc_value     当前断路检测 ADC 采样值（0~4095）
  * - adc_min              最小有效阈值（低于该阈值视为“异常倾向”）
  * - assert_count_n       连续异常计数阈值 N（达到 N 次置位异常）
  * - clear_count_m        连续正常计数阈值 M（达到 M 次清除异常）
  * 返 回 值：0 正常；1 断路/异常
  *
  * 说明：
  * - 本函数不直接读取 ADC，只负责“根据输入采样值”更新状态机，便于主循环按固定周期喂数据
  * - 仅在“应该点亮”（lamp_on=1 且 brightness_percent>0）时参与判定，否则直接清零计数并清除异常
  * - 通过 N/M 连续计数实现去抖，避免 ADC 波动导致的误报/抖动
  */
uint8_t AD_OpenCircuitUpdate(uint8_t zone,
                             uint8_t lamp_on,
                             uint8_t brightness_percent,
                             uint16_t detect_adc_value,
                             uint16_t adc_min,
                             uint8_t assert_count_n,
                             uint8_t clear_count_m)
{
	if (!AD_IsValidIndex3(zone))
	{
		return 0;
	}

	/* 未开灯/亮度为0：不参与断路判断，并逐步清除计数 */
	if ((lamp_on == 0) || (brightness_percent == 0))
	{
		AD_OcAssertCnt[zone - 1] = 0;
		AD_OcClearCnt[zone - 1] = 0;
		AD_OcState[zone - 1] = 0;
		return 0;
	}

	/* 简化阈值逻辑：低于阈值累计 assert；高于等于阈值累计 clear */
	if (detect_adc_value < adc_min)
	{
		AD_OcClearCnt[zone - 1] = 0;
		if (AD_OcAssertCnt[zone - 1] < 255) AD_OcAssertCnt[zone - 1]++;
		if (AD_OcAssertCnt[zone - 1] >= assert_count_n)
		{
			AD_OcState[zone - 1] = 1;
		}
	}
	else
	{
		AD_OcAssertCnt[zone - 1] = 0;
		if (AD_OcClearCnt[zone - 1] < 255) AD_OcClearCnt[zone - 1]++;
		if (AD_OcClearCnt[zone - 1] >= clear_count_m)
		{
			AD_OcState[zone - 1] = 0;
		}
	}

	return AD_OcState[zone - 1];
}
