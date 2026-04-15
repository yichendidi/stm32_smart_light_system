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
  *   - PIR1：PA11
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
	OLED_ShowString(2, 1, "P1:PA11 P2:B10");
	OLED_ShowString(3, 1, "P3:PB11");

	Serial_SendString("\r\n=== PIR UNIT TEST (PA11/PB10/PB11) ===\r\n");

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
	OLED_ShowString(3, 1, "B12 B13 B14 B15 A");

	Serial_SendString("\r\n=== KEY UNIT TEST (PB12~PB15, PA15) ===\r\n");
	Serial_SendString("Print levels periodically (1=idle, 0=pressed)\r\n");

	while (1)
	{
		uint8_t b12 = (uint8_t)GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_12);
		uint8_t b13 = (uint8_t)GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_13);
		uint8_t b14 = (uint8_t)GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_14);
		uint8_t b15 = (uint8_t)GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_15);
		uint8_t a15 = (uint8_t)GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_15);

		/* OLED 每次都刷新，避免“变化太快/没触发刷新”造成误判 */
		OLED_ShowString(4, 1, "                ");
		OLED_ShowNum(4, 1, b12, 1);
		OLED_ShowNum(4, 5, b13, 1);
		OLED_ShowNum(4, 9, b14, 1);
		OLED_ShowNum(4, 13, b15, 1);
		OLED_ShowNum(4, 15, a15, 1);

		/* 串口每 200ms 打印一次：同时带上端口 IDR，方便判断是否读到真实变化 */
		static uint16_t tick = 0;
		if (++tick >= 20)
		{
			tick = 0;
			Serial_Printf("LV: B12=%u B13=%u B14=%u B15=%u A15=%u | IDR_B=0x%04X IDR_A=0x%04X\r\n",
			              b12, b13, b14, b15, a15,
			              (unsigned)GPIO_ReadInputData(GPIOB),
			              (unsigned)GPIO_ReadInputData(GPIOA));
		}

		Delay_ms(10);
	}
}

/* ========================= 业务逻辑（对应 README 业务流程图） ========================= */

typedef enum
{
	APP_MODE_AUTO = 0,
	APP_MODE_MANUAL = 1,
} AppMode;

typedef struct
{
	AppMode mode;
	uint8_t selected_zone; /* 手动模式下当前控制分区：1~3 */

	/* 采集数据 */
	uint16_t light_adc[3];
	uint16_t detect_adc[3];
	uint8_t pir[3];         /* 1=有人，0=无人（语义） */
	uint8_t oc_fault[3];    /* 1=断路/异常 */

	/* 灯状态 */
	uint8_t lamp_on[3];     /* 1=开灯（业务态） */
	uint8_t brightness[3];  /* 0~100 */

	/* 用于报警沿检测 */
	uint8_t last_any_fault;
} AppState;

static AppState g_app;

/* 业务参数（可按实际电路微调） */
#define TH_LIGHT_ADC              3000U  /* 光照阈值：ADC>阈值 视为“光照充足” */
#define AUTO_STEP_ADC             100U   /* 每降低 100 亮度步进一次 */
#define AUTO_STEP_BRIGHT          25U    /* 每步 +25% */
#define MANUAL_BRIGHT_STEP        25U    /* 手动调光步进 */

#define OC_ADC_MIN                200U   /* 断路检测最小有效阈值（按硬件实际调） */
#define OC_ASSERT_N               6U
#define OC_CLEAR_M                3U

static uint8_t clamp_u8(int v, int lo, int hi)
{
	if (v < lo) return (uint8_t)lo;
	if (v > hi) return (uint8_t)hi;
	return (uint8_t)v;
}

static uint8_t App_CalcAutoBrightness(uint16_t light_adc)
{
	if (light_adc >= TH_LIGHT_ADC)
	{
		return 0;
	}

	/* delta = TH - ADC；每降低 AUTO_STEP_ADC -> +AUTO_STEP_BRIGHT% */
	uint16_t delta = (uint16_t)(TH_LIGHT_ADC - light_adc);
	uint16_t step = (uint16_t)(delta / AUTO_STEP_ADC);
	uint16_t br = (uint16_t)(step * AUTO_STEP_BRIGHT);
	if (br > 100) br = 100;
	return (uint8_t)br;
}

static void App_ApplyLampOutputs(void)
{
	for (uint8_t z = 1; z <= 3; z++)
	{
		uint8_t idx = (uint8_t)(z - 1);
		PWM_SetZoneBrightness(z, g_app.brightness[idx]);
		if (g_app.lamp_on[idx] && (g_app.brightness[idx] > 0))
		{
			PWM_ZoneOn(z);
		}
		else
		{
			PWM_ZoneOff(z);
		}
	}
}

static void App_UpdateSensors(void)
{
	for (uint8_t z = 1; z <= 3; z++)
	{
		uint8_t idx = (uint8_t)(z - 1);
		g_app.pir[idx] = PIR_Read(z);
		g_app.light_adc[idx] = AD_GetLightValue(z);
		g_app.detect_adc[idx] = AD_GetDetectValue(z);
	}
}

static void App_UpdateAutoControl(void)
{
	for (uint8_t z = 1; z <= 3; z++)
	{
		uint8_t idx = (uint8_t)(z - 1);
		uint8_t has_motion = g_app.pir[idx];
		uint8_t br = 0;
		uint8_t on = 0;

		if (has_motion)
		{
			br = App_CalcAutoBrightness(g_app.light_adc[idx]);
			on = (br > 0) ? 1 : 0;
		}

		g_app.brightness[idx] = br;
		g_app.lamp_on[idx] = on;
	}
}

static void App_HandleKeyEvent(uint8_t key_code)
{
	if (key_code == 0)
	{
		return;
	}

	/* Key=5：模式切换（两种模式都响应） */
	if (key_code == 5)
	{
		g_app.mode = (g_app.mode == APP_MODE_AUTO) ? APP_MODE_MANUAL : APP_MODE_AUTO;
		return;
	}

	/* 其余按键：只在手动模式响应 */
	if (g_app.mode != APP_MODE_MANUAL)
	{
		return;
	}

	uint8_t z = g_app.selected_zone;
	uint8_t idx = (uint8_t)(z - 1);

	switch (key_code)
	{
		case 1: /* 切换分区 */
			z++;
			if (z > 3) z = 1;
			g_app.selected_zone = z;
			break;

		case 2: /* 亮度+ */
			g_app.brightness[idx] = clamp_u8((int)g_app.brightness[idx] + MANUAL_BRIGHT_STEP, 0, 100);
			break;

		case 3: /* 亮度- */
			g_app.brightness[idx] = clamp_u8((int)g_app.brightness[idx] - MANUAL_BRIGHT_STEP, 0, 100);
			break;

		case 4: /* 开关灯光 */
			g_app.lamp_on[idx] = (uint8_t)(!g_app.lamp_on[idx]);
			break;

		default:
			break;
	}
}

static void App_HandleSerialCommand(uint8_t ch)
{
	/* 可选：给串口/蓝牙一个最小控制面 */
	switch (ch)
	{
		case 'a': case 'A': g_app.mode = APP_MODE_AUTO; break;
		case 'm': case 'M': g_app.mode = APP_MODE_MANUAL; break;
		case '1': g_app.selected_zone = 1; break;
		case '2': g_app.selected_zone = 2; break;
		case '3': g_app.selected_zone = 3; break;
		case '+': App_HandleKeyEvent(2); break;
		case '-': App_HandleKeyEvent(3); break;
		case 't': case 'T': App_HandleKeyEvent(4); break;
		case 's': case 'S':
			Serial_Printf("MODE=%s Z=%u\r\n", (g_app.mode == APP_MODE_AUTO) ? "AUTO" : "MANUAL", g_app.selected_zone);
			break;
		default:
			break;
	}
}

static void App_UpdateOpenCircuitAndAlarm(void)
{
	uint8_t any_fault = 0;
	for (uint8_t z = 1; z <= 3; z++)
	{
		uint8_t idx = (uint8_t)(z - 1);
		g_app.oc_fault[idx] = AD_OpenCircuitUpdate(z,
		                                         g_app.lamp_on[idx],
		                                         g_app.brightness[idx],
		                                         g_app.detect_adc[idx],
		                                         OC_ADC_MIN,
		                                         OC_ASSERT_N,
		                                         OC_CLEAR_M);
		if (g_app.oc_fault[idx]) any_fault = 1;
	}

	/* 只在“故障从无->有”的沿触发一次报警，避免主循环被阻塞式报警卡死 */
	if (any_fault && !g_app.last_any_fault)
	{
		Alarm_BeepFlash(1);
	}
	g_app.last_any_fault = any_fault;
}

static void App_OLEDRender(void)
{
	/* 4 行 x 16 字符：信息尽量紧凑 */
	OLED_ShowString(1, 1, (g_app.mode == APP_MODE_AUTO) ? "MODE:AUTO   " : "MODE:MANUAL ");

	/* Line2: 当前选区 + PIR 位图 */
	OLED_ShowString(2, 1, "Z:");
	OLED_ShowNum(2, 3, g_app.selected_zone, 1);
	OLED_ShowString(2, 5, " PIR:");
	OLED_ShowNum(2, 10, g_app.pir[0], 1);
	OLED_ShowNum(2, 11, g_app.pir[1], 1);
	OLED_ShowNum(2, 12, g_app.pir[2], 1);

	/* Line3: 三分区亮度 */
	OLED_ShowString(3, 1, "B:");
	OLED_ShowNum(3, 3, g_app.brightness[0], 3);
	OLED_ShowNum(3, 7, g_app.brightness[1], 3);
	OLED_ShowNum(3, 11, g_app.brightness[2], 3);

	/* Line4: 三分区故障位 */
	OLED_ShowString(4, 1, "OC:");
	OLED_ShowNum(4, 4, g_app.oc_fault[0], 1);
	OLED_ShowNum(4, 5, g_app.oc_fault[1], 1);
	OLED_ShowNum(4, 6, g_app.oc_fault[2], 1);
	OLED_ShowString(4, 8, "L:");
	OLED_ShowNum(4, 10, g_app.light_adc[0], 4); /* 只显示光敏1，避免太挤；串口会完整上报 */
}

static void App_SerialReport(void)
{
	Serial_Printf("MODE=%c Z=%u | PIR=%u%u%u | L=%u,%u,%u | B=%u,%u,%u | ON=%u,%u,%u | OC=%u%u%u\r\n",
	              (g_app.mode == APP_MODE_AUTO) ? 'A' : 'M',
	              g_app.selected_zone,
	              g_app.pir[0], g_app.pir[1], g_app.pir[2],
	              g_app.light_adc[0], g_app.light_adc[1], g_app.light_adc[2],
	              g_app.brightness[0], g_app.brightness[1], g_app.brightness[2],
	              g_app.lamp_on[0], g_app.lamp_on[1], g_app.lamp_on[2],
	              g_app.oc_fault[0], g_app.oc_fault[1], g_app.oc_fault[2]);
}

static void App_Init(void)
{
	OLED_Init();
	OLED_Clear();

	Serial_Init();
	PWM_Init();
	AD_Init();
	PIR_Init();
	Key_Init();
	Alarm_Init();

	g_app.mode = APP_MODE_AUTO;
	g_app.selected_zone = 1;
	g_app.last_any_fault = 0;

	/* 默认手动亮度给个中值；灯默认关闭 */
	for (uint8_t z = 1; z <= 3; z++)
	{
		uint8_t idx = (uint8_t)(z - 1);
		g_app.brightness[idx] = 50;
		g_app.lamp_on[idx] = 0;
		PWM_SetZoneBrightness(z, g_app.brightness[idx]);
		PWM_ZoneOff(z);
	}

	OLED_ShowString(1, 1, "SMART LIGHTING");
	OLED_ShowString(2, 1, "Init OK...");
	Serial_SendString("\r\n=== APP START ===\r\n");
	Delay_ms(500);
	OLED_Clear();
}

static void App_Tick10ms(void)
{
	/* 串口命令（模拟蓝牙控制） */
	if (Serial_GetRxFlag())
	{
		uint8_t ch = Serial_GetRxData();
		App_HandleSerialCommand(ch);
	}

	/* 采集 */
	App_UpdateSensors();

	/* 按键（手动模式控制） */
	uint8_t key = Key_GetNum();
	App_HandleKeyEvent(key);

	/* 控制策略 */
	if (g_app.mode == APP_MODE_AUTO)
	{
		App_UpdateAutoControl();
	}
	/* 手动模式：g_app.lamp_on/brightness 保持并由按键更新 */

	/* 输出 */
	App_ApplyLampOutputs();

	/* 断路检测 + 报警 */
	App_UpdateOpenCircuitAndAlarm();

	/* OLED & 上报：做周期性刷新/发送，降低闪烁与串口刷屏 */
	static uint16_t ui_tick = 0;
	if (++ui_tick >= 20) /* 200ms */
	{
		ui_tick = 0;
		App_OLEDRender();
	}

	static uint16_t rpt_tick = 0;
	if (++rpt_tick >= 50) /* 500ms */
	{
		rpt_tick = 0;
		App_SerialReport();
	}
}

static void App_Run(void)
{
	App_Init();
	while (1)
	{
		App_Tick10ms();
		Delay_ms(10);
	}
}




void SystemClock_Config(void)
{
    RCC_DeInit();  // 复位RCC寄存器
    ErrorStatus HSEStartUpStatus;

    // 1. 使能外部高速晶振 HSE (8MHz)
    RCC_HSEConfig(RCC_HSE_ON);
    HSEStartUpStatus = RCC_WaitForHSEStartUp();

    if(HSEStartUpStatus == SUCCESS)
    {
        // 2. 配置FLASH预取缓冲区，提高72MHz运行稳定性
        FLASH_PrefetchBufferCmd(FLASH_PrefetchBuffer_Enable);
        FLASH_SetLatency(FLASH_Latency_2);

        // 3. 设置总线分频
        RCC_HCLKConfig(RCC_SYSCLK_Div1);    // AHB = 72MHz
        RCC_PCLK1Config(RCC_HCLK_Div2);     // APB1 = 36MHz (最大只能36M)
        RCC_PCLK2Config(RCC_HCLK_Div1);     // APB2 = 72MHz

        // 4. 配置PLL：HSE 8MHz * 9 = 72MHz
        RCC_PLLConfig(RCC_PLLSource_HSE_Div1, RCC_PLLMul_9);
        RCC_PLLCmd(ENABLE);  // 使能PLL

        // 5. 等待PLL稳定，切换为系统时钟
        while(RCC_GetFlagStatus(RCC_FLAG_PLLRDY) == RESET);
        RCC_SYSCLKConfig(RCC_SYSCLKSource_PLLCLK);

        // 6. 确认时钟切换成功
        while(RCC_GetSYSCLKSource() != 0x08);
    }
}


int main(void)
{
	// RCC_SYSCLKConfig(RCC_SYSCLKSource_HSI);
	SystemClock_Config();

	App_Run();

}




/*************************************************************************************************************************************************************************** */


