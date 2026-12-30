#include <stdio.h>
#include <stdbool.h>

#include "driver/gpio.h"
#include "driver/gptimer.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "GPTIMER";

#define LED_GPIO GPIO_NUM_15
#define TIMER_RESOLUTION_HZ 1000000u // 1 тик = 1 мкс
#define ALARM_PERIOD_US 500000u
#define POLL_PERIOD_MS 700

static gptimer_handle_t gptimer_alarm;
static gptimer_handle_t gptimer_clock;

static volatile bool led_on = false;
static volatile uint32_t alarm_count = 0;

static bool IRAM_ATTR on_timer_alarm(gptimer_handle_t timer,
									 const gptimer_alarm_event_data_t *edata,
									 void *user_ctx)
{
	(void)timer;
	(void)edata;
	(void)user_ctx;

	led_on = !led_on;
	gpio_set_level(LED_GPIO, led_on ? 1 : 0);
	alarm_count++;
	return false;
}

static void setup_led(void)
{
	// Налаштування GPIO pin
	gpio_reset_pin(LED_GPIO);
	gpio_set_direction(LED_GPIO, GPIO_MODE_OUTPUT);
	gpio_set_level(LED_GPIO, 0);
}

static void setup_gptimer_alarm(void)
{
	// 1. Налаштування параметрів та створення таймера
	gptimer_config_t config = {
		.clk_src = GPTIMER_CLK_SRC_DEFAULT,	  //  Вибір джерела тактування (APB_CLK, 80 МГц)
		.direction = GPTIMER_COUNT_UP,		  // Напрямок лічби: вгору (0 -> max)
		.resolution_hz = TIMER_RESOLUTION_HZ, // Роздільна здатність таймера в Гц
	};
	// Виділення апаратного ресурсу таймера та збереження його дескриптора в gptimer_alarm
	ESP_ERROR_CHECK(gptimer_new_timer(&config, &gptimer_alarm));

	// 2. Реєстрація обробника переривань (Callback)
	gptimer_event_callbacks_t cbs = {
		.on_alarm = on_timer_alarm, // Вказівник на функцію-обробник
	};
	// Прив'язка callback-функції до таймера (NULL — користувацькі дані не використовуються)
	ESP_ERROR_CHECK(gptimer_register_event_callbacks(gptimer_alarm, &cbs, NULL));

	// 3. Налаштування порогу спрацювання (Alarm)
	gptimer_alarm_config_t alarm = {
		.reload_count = 0,					// Початкове значення
		.alarm_count = ALARM_PERIOD_US,		// Порогове значення спрацювання
		.flags.auto_reload_on_alarm = true, // Автоматичний перезапуск (циклічний режим)
	};
	// Застосування налаштувань порогу до таймера
	ESP_ERROR_CHECK(gptimer_set_alarm_action(gptimer_alarm, &alarm));

	// 4. Увімкнення та запуск таймера
	// Переведення таймера в стан готовності
	ESP_ERROR_CHECK(gptimer_enable(gptimer_alarm));
	// 5.Старт таймера
	ESP_ERROR_CHECK(gptimer_start(gptimer_alarm));
}

static void setup_gptimer_clock(void)
{
	// 1. Налаштування параметрів та створення таймера
	gptimer_config_t config = {
		.clk_src = GPTIMER_CLK_SRC_DEFAULT,	  // Вибір джерела тактування
		.direction = GPTIMER_COUNT_UP,		  // Напрямок рахунку: вгору (0 -> max)
		.resolution_hz = TIMER_RESOLUTION_HZ, // Роздільна здатність таймера в Гц
	};
	ESP_ERROR_CHECK(gptimer_new_timer(&config, &gptimer_clock));
	// 2. Увімкнення та запуск
	// Переведення таймера в стан готовності
	ESP_ERROR_CHECK(gptimer_enable(gptimer_clock));
	// Старт таймера
	ESP_ERROR_CHECK(gptimer_start(gptimer_clock));
}

void app_main(void)
{
	setup_led();
	setup_gptimer_clock();
	setup_gptimer_alarm();

	ESP_LOGI(TAG, "alarm=%u us, poll=%d ms, LED GPIO%d",
			 (unsigned)ALARM_PERIOD_US, POLL_PERIOD_MS, (int)LED_GPIO);
	// ESP_LOGI(TAG, "gpt_clk = вільний TIMG; alarm_raw скидається кожні %u us",
	// 		 (unsigned)ALARM_PERIOD_US);

	while (1)
	{
		uint64_t clk_us = 0;
		uint64_t alarm_raw = 0;
		// Зчитує поточні значення лічильників з апаратних таймерів
		gptimer_get_raw_count(gptimer_clock, &clk_us);
		gptimer_get_raw_count(gptimer_alarm, &alarm_raw);

		// Зчитує системний час мкс
		const int64_t sys_us = esp_timer_get_time();

		ESP_LOGI(TAG,
				 "alarms=%lu led=%s | gpt_clk=%llu us | alarm_raw=%llu us | esp_timer=%lld us",
				 (unsigned long)alarm_count,
				 led_on ? "ON" : "OFF",
				 (unsigned long long)clk_us,
				 (unsigned long long)alarm_raw,
				 (long long)sys_us);

		vTaskDelay(pdMS_TO_TICKS(POLL_PERIOD_MS));
	}
}