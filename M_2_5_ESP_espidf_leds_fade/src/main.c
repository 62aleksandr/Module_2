#include <stdio.h>
#include <stdbool.h>

#include "driver/ledc.h"
#include "esp_err.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "ledc-fade";

#define LED_GPIO GPIO_NUM_15
#define LEDC_TIMER LEDC_TIMER_0
#define LEDC_MODE LEDC_LOW_SPEED_MODE
#define LEDC_CHANNEL LEDC_CHANNEL_0

#define LEDC_DUTY_RES LEDC_TIMER_10_BIT // Розрядність 10 біт (значення 0..1023)
#define LEDC_MAX_DUTY ((1 << 10) - 1)	// Максимальне заповнення ШІМ = 1023
#define LEDC_FREQUENCY_HZ 5000u			// Частота ШІМ = 5 кГц

#define FADE_TIME_MS 1500 // Час плавного розпалювання/згасання (1.5 сек)
#define HOLD_TIME_MS 300  // Пауза в крайніх точках (0.3 сек)

static void setup_ledc_timer(void)
{
	// 1. Налаштування та запуск таймера  (автоматично налаштує 18-бітний дробовий дільник)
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
	// 2.Налаштування каналу та старт генерації ШІМ
	ledc_channel_config_t channel_conf = {
		.speed_mode = LEDC_MODE,		// Режим швидкості (має збігатися з режимом таймера)
		.channel = LEDC_CHANNEL,		// Номер каналу ШІМ (від 0 до 7)
		.timer_sel = LEDC_TIMER,		// Прив'язка каналу до налаштованого таймера (0..3)
		.intr_type = LEDC_INTR_DISABLE, // Переривання після завершення загасання (вимкнено)
		.gpio_num = LED_GPIO,			// Номер виводу (піна), на який подається сигнал ШІМ
		.duty = 0,						// Початкове заповнення ШІМ: 0 = вимкнений
		.hpoint = 0,					// Точка зсуву фази імпульсу (0 = старт на початку циклу)
	};
	ESP_ERROR_CHECK(ledc_channel_config(&channel_conf));

	// 3. Встановлення системного сервісу апаратного загасання (Fade)
	// Запуск драйвера плавної зміни яскравості (0 = стандартні прапори переривань)
	ESP_ERROR_CHECK(ledc_fade_func_install(0));
}

void app_main(void)
{
	setup_ledc_timer();
	setup_ledc_channel();

	ESP_LOGI(TAG, "LEDC Fade started: GPIO%d, freq=%u Hz, fade=%d ms",
			 (int)LED_GPIO, (unsigned)LEDC_FREQUENCY_HZ, FADE_TIME_MS);

	while (1)
	{
		// Плавне збільшення яскравості від 0 до максимуму (1023)
		ESP_LOGI(TAG, "Fading UP...");
		// Розрахунок параметрів ON
		ESP_ERROR_CHECK(ledc_set_fade_with_time(LEDC_MODE, LEDC_CHANNEL, LEDC_MAX_DUTY, FADE_TIME_MS));
		// Запуск з очікуванням завершення (CPU вільний для інших задач)
		ESP_ERROR_CHECK(ledc_fade_start(LEDC_MODE, LEDC_CHANNEL, LEDC_FADE_WAIT_DONE));

		vTaskDelay(pdMS_TO_TICKS(HOLD_TIME_MS));

		// Плавне зменшення яскравості від 1023 до 0
		ESP_LOGI(TAG, "Fading DOWN...");
		// Розрахунок параметрів загасання
		ESP_ERROR_CHECK(ledc_set_fade_with_time(LEDC_MODE, LEDC_CHANNEL, 0, FADE_TIME_MS));
		// Запуск OFF з очікуванням завершення
		ESP_ERROR_CHECK(ledc_fade_start(LEDC_MODE, LEDC_CHANNEL, LEDC_FADE_WAIT_DONE));

		vTaskDelay(pdMS_TO_TICKS(HOLD_TIME_MS));
	}
}