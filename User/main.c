#include "stm32f10x.h"                  // Device header
#include "LED_BUZZER.h"
#include "Delay.h"
#include "OLED.h"
#include "Serial.h"
#include "PWM.h"
#include "AD.h"
#include "PIR.h"
#include "Key.h"

/**
  * 函    数：LED_BUZZER（声光报警）单元测试
  * 参    数：无
  * 返 回 值：无
  *
  * 测试目标：
  * - 验证 PB8 蜂鸣器（高电平响）与 PB9 报警灯（低电平亮）初始化正常
  * - 验证报警节拍：亮/响 500ms，灭/停 500ms，循环执行
  *
  * 说明：
  * - 该测试为阻塞式死循环测试，上电后会一直运行，便于在 Proteus/实物板观察。
  */
static void LED_BUZZER_UnitTest(void)
{
	Alarm_Init();
	OLED_Clear();
	OLED_ShowString(1, 1, "LED_BUZZER TEST");
	OLED_ShowString(2, 1, "500ms ON/OFF");

	while (1)
	{
		Alarm_BeepFlash(1);		// 1 次 = 500ms 响/亮 + 500ms 停/灭
	}
}

/**
  * 函    数：Serial（串口/模拟蓝牙）单元测试
  * 参    数：无
  * 返 回 值：无
  *
  * 测试目标：
  * - 验证 USART1 初始化正常（PA9=TX，PA10=RX，默认 9600 8N1）
  * - 周期性发送“心跳/计数”字符串，便于串口监视器观察
  * - 接收单字节后立即回显（Echo），验证 RX 中断与收发链路
  *
  * 使用方法：
  * - 打开串口监视器（与工程一致：9600，8N1）
  * - 向板子发送任意字符，串口会回显：RX:<char> (0xXX)
  */
static void Serial_UnitTest(void)
{
	uint32_t counter = 0;

	RCC_SYSCLKConfig(RCC_SYSCLKSource_HSI);

	Serial_Init();
	OLED_Clear();
	OLED_ShowString(1, 1, "SERIAL TEST");
	OLED_ShowString(2, 1, "USART1 9600");

	Serial_SendString("\r\n=== SERIAL UNIT TEST (USART1 9600 8N1) ===\r\n");
	Serial_SendString("Type any char, device will echo it.\r\n");

	while (1)
	{
		Serial_Printf("HB:%lu\r\n", counter++);

		/*如有收到数据则回显*/
		if (Serial_GetRxFlag())
		{
			uint8_t ch = Serial_GetRxData();
			Serial_Printf("RX:%c (0x%02X)\r\n", ch, ch);

			/*OLED 上显示最近一次收到的字符（不可见字符会显示异常属正常现象）*/
			OLED_ShowString(3, 1, "Last RX:");
			OLED_ShowChar(3, 9, ch);
		}

		Delay_ms(1000);
	}
}

/**
  * 函    数：PWM（分区照明）单元测试
  * 参    数：无
  * 返 回 值：无
  *
  * 测试目标：
  * - 验证 3 路 PWM 输出初始化正确：
  *   - 分区1：PA6  TIM3_CH1
  *   - 分区2：PA7  TIM3_CH2
  *   - 分区3：PB0  TIM3_CH3
  * - 验证接口：开关灯、调节亮度（0~100%）
  *
  * 测试内容：
  * - 依次打开 3 个分区并做 0->100->0 的亮度渐变
  * - 再统一关闭 3 个分区
  */
static void PWM_UnitTest(void)
{
	uint8_t zone;
	int brightness;

	PWM_Init();
	OLED_Clear();
	OLED_ShowString(1, 1, "PWM TEST");
	OLED_ShowString(2, 1, "Z1:PA6 Z2:PA7");
	OLED_ShowString(3, 1, "Z3:PB0 TIM3");

	while (1)
	{
		for (zone = 1; zone <= 3; zone++)
		{
			OLED_ShowString(4, 1, "ZONE:");
			OLED_ShowNum(4, 6, zone, 1);
			OLED_ShowString(4, 8, "BRT:");

			/*开灯并渐亮*/
			PWM_SetZoneBrightness(zone, 0);
			PWM_ZoneOn(zone);
			for (brightness = 0; brightness <= 100; brightness += 5)
			{
				PWM_SetZoneBrightness(zone, (uint8_t)brightness);
				OLED_ShowNum(4, 12, (uint16_t)brightness, 3);
				Delay_ms(50);
			}

			/*渐暗*/
			for (brightness = 100; brightness >= 0; brightness -= 5)
			{
				PWM_SetZoneBrightness(zone, (uint8_t)brightness);
				OLED_ShowNum(4, 12, (uint16_t)brightness, 3);
				Delay_ms(50);
			}

			/*关灯并停留一下，便于观察切换*/
			PWM_ZoneOff(zone);
			Delay_ms(300);
		}

		/*全部关闭*/
		PWM_ZoneOff(1);
		PWM_ZoneOff(2);
		PWM_ZoneOff(3);
		Delay_ms(500);
	}
}

/**
  * 函    数：AD（ADC 采集：光敏传感器）单元测试
  * 参    数：无
  * 返 回 值：无
  *
  * 测试目标：
  * - 只验证 3 路光敏 ADC 采集：
  *   - 光敏1/2/3：PA0/PA1/PA2 -> ADC1_IN0/1/2
  */
static void AD_LightSensor_UnitTest(void)
{
	uint16_t l1, l2, l3;

	Serial_Init();
	AD_Init();

	OLED_Clear();
	OLED_ShowString(1, 1, "AD LIGHT TEST");
	OLED_ShowString(2, 1, "PA0 PA1 PA2");
	Serial_SendString("\r\n=== AD LIGHT UNIT TEST (PA0/PA1/PA2) ===\r\n");

	while (1)
	{
		l1 = AD_GetLightValue(1);
		l2 = AD_GetLightValue(2);
		l3 = AD_GetLightValue(3);

		Serial_Printf("L1:%4u L2:%4u L3:%4u\r\n", l1, l2, l3);

		OLED_ShowString(3, 1, "L1:");
		OLED_ShowNum(3, 4, l1, 4);
		OLED_ShowString(3, 9, "L2:");
		OLED_ShowNum(3, 12, l2, 4);

		OLED_ShowString(4, 1, "L3:");
		OLED_ShowNum(4, 4, l3, 4);

		Delay_ms(200);
	}
}

/**
  * 函    数：AD（ADC 采集：断路检测）单元测试
  * 参    数：无
  * 返 回 值：无
  *
  * 测试目标：
  * - 只验证 3 路断路检测 ADC 采集：
  *   - 检测1/2/3：PA3/PA4/PA5 -> ADC1_IN3/4/5
  * - 演示断路检测判定接口（连续计数去抖）
  *
  * 说明：
  * - 阈值 `adc_min` 需要按你的断路检测电路实际调整
  * - 这里让 PWM 分区1~3 都以固定亮度常亮，用于同时验证 3 路断路检测
  *   （模拟“应该点亮”的条件：lamp_on=1 且 brightness_percent>0）
  */
static void AD_OpenCircuit_UnitTest(void)
{
	uint16_t d1, d2, d3;
	uint8_t oc1, oc2, oc3;

	const uint16_t adc_min = 200;   /* 按硬件实际调 */
	const uint8_t assert_n = 6;     /* 连续低于阈值 N 次判异常 */
	const uint8_t clear_m  = 3;     /* 连续恢复 M 次清除异常 */
	const uint8_t test_brightness = 50; /* 测试亮度：三个分区统一使用 */

	Serial_Init();
	AD_Init();
	PWM_Init();

	/* 让 3 个分区都常亮，便于同时观察 3 路断路检测 */
	PWM_SetZoneBrightness(1, test_brightness);
	PWM_SetZoneBrightness(2, test_brightness);
	PWM_SetZoneBrightness(3, test_brightness);
	PWM_ZoneOn(1);
	PWM_ZoneOn(2);
	PWM_ZoneOn(3);

	OLED_Clear();
	OLED_ShowString(1, 1, "AD OC TEST");
	OLED_ShowString(2, 1, "PA3 PA4 PA5");

	Serial_SendString("\r\n=== AD OPEN-CIRCUIT UNIT TEST (PA3/PA4/PA5) ===\r\n");
	Serial_Printf("ADC_MIN=%u, N=%u, M=%u\r\n", adc_min, assert_n, clear_m);

	while (1)
	{
		d1 = AD_GetDetectValue(1);
		d2 = AD_GetDetectValue(2);
		d3 = AD_GetDetectValue(3);

		/* 演示：三个分区都认为“开灯且亮度>0” */
		oc1 = AD_OpenCircuitUpdate(1, 1, test_brightness, d1, adc_min, assert_n, clear_m);
		oc2 = AD_OpenCircuitUpdate(2, 1, test_brightness, d2, adc_min, assert_n, clear_m);
		oc3 = AD_OpenCircuitUpdate(3, 1, test_brightness, d3, adc_min, assert_n, clear_m);

		Serial_Printf("D1:%4u D2:%4u D3:%4u | OC:%u%u%u\r\n", d1, d2, d3, oc1, oc2, oc3);

		OLED_ShowString(3, 1, "D1:");
		OLED_ShowNum(3, 4, d1, 4);
		OLED_ShowString(3, 9, "D2:");
		OLED_ShowNum(3, 12, d2, 4);

		OLED_ShowString(4, 1, "D3:");
		OLED_ShowNum(4, 4, d3, 4);
		OLED_ShowString(4, 9, "OC:");
		OLED_ShowNum(4, 12, oc1, 1);
		OLED_ShowNum(4, 13, oc2, 1);
		OLED_ShowNum(4, 14, oc3, 1);

		Delay_ms(200);
	}
}

/**
  * 函    数：PIR（热释电/有人活动）单元测试
  * 参    数：无
  * 返 回 值：无
  *
  * 测试目标：
  * - 验证 3 路 GPIO 数字输入读取正常（不走 ADC）：
  *   - PIR1：PA8
  *   - PIR2：PB10
  *   - PIR3：PB11
  *
  * 显示方式：
  * - OLED 第 3 行显示 P1/P2/P3 当前电平（0/1）
  * - 串口周期打印：PIR: <p1><p2><p3>  ALL=0xX
  */
static void PIR_UnitTest(void)
{
	uint8_t p1, p2, p3, all;

	Serial_Init();
	PIR_Init();

	OLED_Clear();
	OLED_ShowString(1, 1, "PIR TEST");
	OLED_ShowString(2, 1, "P1:PA8 P2:B10");
	OLED_ShowString(3, 1, "P3:PB11");

	Serial_SendString("\r\n=== PIR UNIT TEST (PA8/PB10/PB11) ===\r\n");

	while (1)
	{
		p1 = PIR_Read(1);
		p2 = PIR_Read(2);
		p3 = PIR_Read(3);
		all = PIR_ReadAll();

		Serial_Printf("PIR:%u%u%u ALL=0x%X\r\n", p1, p2, p3, all);

		OLED_ShowString(4, 1, "P1:");
		OLED_ShowNum(4, 4, p1, 1);
		OLED_ShowString(4, 6, "P2:");
		OLED_ShowNum(4, 9, p2, 1);
		OLED_ShowString(4, 11, "P3:");
		OLED_ShowNum(4, 14, p3, 1);

		Delay_ms(200);
	}
}

/**
  * 函    数：Key（五按键）单元测试
  * 参    数：无
  * 返 回 值：无
  *
  * 测试目标：
  * - 验证 5 个按键 GPIO 输入与去抖扫描正常（内部上拉、低电平有效）：
  *   - PB12：切换片区
  *   - PB13：亮度+
  *   - PB14：亮度-
  *   - PB15：开关灯光
  *   - PA15：模式切换（Key_Init 内会关闭 JTAG 释放 PA15）
  *
  * 显示方式：
  * - OLED 显示最近一次按键键码与名称
  * - 串口打印按键事件（按下一次触发一次，按住不重复）
  */
static void Key_UnitTest(void)
{
	Serial_Init();
	Key_Init();

	OLED_Clear();
	OLED_ShowString(1, 1, "KEY TEST");
	OLED_ShowString(2, 1, "PB12-15, PA15");
	OLED_ShowString(3, 1, "B12 B13 B14 B15 A15");

	Serial_SendString("\r\n=== KEY UNIT TEST (PB12~PB15, PA15) ===\r\n");
	Serial_SendString("Print levels when changed (1=idle, 0=pressed)\r\n");

	while (1)
	{
		uint8_t b12 = (uint8_t)GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_12);
		uint8_t b13 = (uint8_t)GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_13);
		uint8_t b14 = (uint8_t)GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_14);
		uint8_t b15 = (uint8_t)GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_15);
		uint8_t a15 = (uint8_t)GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_15);

		static uint8_t last_b12 = 0xFF, last_b13 = 0xFF, last_b14 = 0xFF, last_b15 = 0xFF, last_a15 = 0xFF;

		/* 仅在电平变化时打印，避免刷屏 */
		if ((b12 != last_b12) || (b13 != last_b13) || (b14 != last_b14) || (b15 != last_b15) || (a15 != last_a15))
		{
			last_b12 = b12; last_b13 = b13; last_b14 = b14; last_b15 = b15; last_a15 = a15;

			Serial_Printf("PB12=%u PB13=%u PB14=%u PB15=%u PA15=%u\r\n", b12, b13, b14, b15, a15);

			/* OLED 同步显示一行电平 */
			OLED_ShowString(4, 1, "                ");
			OLED_ShowNum(4, 1, b12, 1);
			OLED_ShowNum(4, 5, b13, 1);
			OLED_ShowNum(4, 9, b14, 1);
			OLED_ShowNum(4, 13, b15, 1);
			/* PA15 放不下完整间隔，就紧凑显示在末尾 */
			OLED_ShowNum(4, 15, a15, 1);
		}

		Delay_ms(10);
	}
}

int main(void)
{
	RCC_SYSCLKConfig(RCC_SYSCLKSource_HSI);

	OLED_Init();
	/* 选择要运行的单元测试 */
	// LED_BUZZER_UnitTest();
	// Serial_UnitTest();
	// PWM_UnitTest();
	// AD_LightSensor_UnitTest();
	// AD_OpenCircuit_UnitTest();
	// PIR_UnitTest();
	Key_UnitTest();
}




/*************************************************************************************************************************************************************************** */


