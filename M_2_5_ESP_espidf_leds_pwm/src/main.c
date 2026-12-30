#include <stdio.h>
#include <stdbool.h>

#include "driver/ledc.h"
#include "esp_err.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "ledc-pwm";

#define LED_GPIO GPIO_NUM_15
#define LEDC_TIMER LEDC_TIMER_0
#define LEDC_MODE LEDC_LOW_SPEED_MODE
#define LEDC_CHANNEL LEDC_CHANNEL_0

#define LEDC_DUTY_RES LEDC_TIMER_10_BIT				  // Розрядність 10 біт (значення 0..1023)
#define LEDC_MAX_DUTY ((1 << 10) - 1)				  // Максимальне заповнення ШІМ = 1023
#define LEDC_FREQUENCY_HZ 5000u						  // Частота ШІМ = 5 кГц
#define LEDC_DUTY_5_PERCENT (LEDC_MAX_DUTY * 5 / 100) // 30% заповнення (~306 з 1023)

static void setup_ledc_timer(void)
{
	// 1. Налаштування та запуск таймера (автоматично налаштує 18-бітний дробовий дільник)
	ledc_timer_config_t timer_conf = {
		.speed_mode = LEDC_MODE,		  // Режим швидкості (HIGH_SPEED або LOW_SPEED)
		.duty_resolution = LEDC_DUTY_RES, // Розрядність ШІМ у бітах (глибина регулювання)
		.timer_num = LEDC_TIMER,		  // Номер апаратного таймера (0..3)
		.freq_hz = LEDC_FREQUENCY_HZ,	  // Несуча частота ШІМ у Гц
		.clk_cfg = LEDC_AUTO_CLK,		  // Автоматичний вибір джерела тактування
	};
	// Застосування конфігурації
	ESP_ERROR_CHECK(ledc_timer_config(&timer_conf));
}

static void setup_ledc_channel(void)
{
	// 2. Налаштування каналу та старт генерації ШІМ
	ledc_channel_config_t channel_conf = {
		.speed_mode = LEDC_MODE,		// Режим швидкості (має збігатися з режимом таймера)
		.channel = LEDC_CHANNEL,		// Номер каналу ШІМ (від 0 до 7)
		.timer_sel = LEDC_TIMER,		// Прив'язка каналу до налаштованого таймера (0..3)
		.intr_type = LEDC_INTR_DISABLE, // Переривання вимкнено
		.gpio_num = LED_GPIO,			// Номер виводу (піна), на який подається сигнал ШІМ
		.duty = 0,						// Початкове заповнення ШІМ: 0 = вимкнений
		.hpoint = 0,					// Точка зсуву фази імпульсу (0 = старт на початку циклу)
	};
	ESP_ERROR_CHECK(ledc_channel_config(&channel_conf));
}

void app_main(void)
{
	setup_ledc_timer();
	setup_ledc_channel();

	// Запис нового значення заповнення (30% ON / 70% OFF) у буфер каналу
	ESP_ERROR_CHECK(ledc_set_duty(LEDC_MODE, LEDC_CHANNEL, LEDC_DUTY_5_PERCENT));
	// Апаратне застосування заданого заповнення до виходу ШІМ
	ESP_ERROR_CHECK(ledc_update_duty(LEDC_MODE, LEDC_CHANNEL));

	ESP_LOGI(TAG, "LEDC PWM started: GPIO%d, freq=%u Hz, duty=%d (30%%)",
			 (int)LED_GPIO, (unsigned)LEDC_FREQUENCY_HZ, LEDC_DUTY_5_PERCENT);

	while (1)
	{
		// Фонова затримка, оскільки ШІМ генерується апаратно без участі CPU
		vTaskDelay(pdMS_TO_TICKS(1000));
	}
}