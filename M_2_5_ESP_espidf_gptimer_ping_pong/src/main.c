#include <stdio.h>
#include <stdbool.h>
#include <stdatomic.h>

#include "driver/gpio.h"
#include "driver/gptimer.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "PING_PONG_TMR";

#define LED_GPIO GPIO_NUM_15
#define TIMER_RESOLUTION_HZ 1000000u // 1 тик = 1 мкс

#define ON_TIME_US 200000u	// Время свечения (200 мс)
#define OFF_TIME_US 800000u // Время паузы (800 мс)
#define POLL_PERIOD_MS 350

static gptimer_handle_t timer_on;
static gptimer_handle_t timer_off;

static atomic_bool led_on = false;
static atomic_uint_fast32_t cycle_count = 0;

// Коллбек спрацьовує, коли вичерпано час ON (ON_TIME_US)
static bool IRAM_ATTR on_timer_on_alarm(gptimer_handle_t timer,
										const gptimer_alarm_event_data_t *edata,
										void *user_ctx)
{
	(void)edata;
	(void)user_ctx;

	// 1. Зупиняємо та обнуляємо поточний таймер
	gptimer_stop(timer);
	gptimer_set_raw_count(timer, 0);

	// 2. Вимикаємо світлодіод
	atomic_store(&led_on, false);
	gpio_set_level(LED_GPIO, 0);

	// 3. Запускаємо таймер OFF
	gptimer_start(timer_off);

	return false;
}

// Коллбек спрацьовує, коли вичерпано час OFF (OFF_TIME_US)
static bool IRAM_ATTR on_timer_off_alarm(gptimer_handle_t timer,
										 const gptimer_alarm_event_data_t *edata,
										 void *user_ctx)
{
	(void)edata;
	(void)user_ctx;

	// 1. Зупиняємо та обнуляємо поточний таймер
	gptimer_stop(timer);
	gptimer_set_raw_count(timer, 0);

	// 2. Вмикаємо світлодіод та рахуємо повний цикл
	atomic_store(&led_on, true);
	gpio_set_level(LED_GPIO, 1);
	atomic_fetch_add(&cycle_count, 1);

	// 3. Запускаємо таймер ON
	gptimer_start(timer_on);

	return false;
}

static void setup_led(void)
{
	// Налаштування GPIO pin
	gpio_reset_pin(LED_GPIO);
	gpio_set_direction(LED_GPIO, GPIO_MODE_OUTPUT);
	gpio_set_level(LED_GPIO, 0);
}

// Універсальна функція налаштування одноразового таймера
static void init_single_shot_timer(gptimer_handle_t *out_timer, uint64_t period_us, gptimer_alarm_cb_t cb)
{
	// 1. Налаштування параметрів та створення таймера
	gptimer_config_t config = {
		.clk_src = GPTIMER_CLK_SRC_DEFAULT,	  //  Вибір джерела тактування (APB_CLK, 80 МГц)
		.direction = GPTIMER_COUNT_UP,		  // Напрямок лічби: вгору (0 -> max)
		.resolution_hz = TIMER_RESOLUTION_HZ, // Роздільна здатність таймера в Гц
	};
	// Виділення апаратного ресурсу таймера та збереження його дескриптора в out_timer
	ESP_ERROR_CHECK(gptimer_new_timer(&config, out_timer));
	// 2. Реєстрація обробника переривань (Callback)
	gptimer_event_callbacks_t cbs = {
		.on_alarm = cb, // Вказівник на функцію-обробник
	};
	// Прив'язка callback-функції до таймера (NULL — користувацькі дані не використовуються)
	ESP_ERROR_CHECK(gptimer_register_event_callbacks(*out_timer, &cbs, NULL));
	// 3. Налаштування порогу спрацювання (Alarm)
	gptimer_alarm_config_t alarm = {
		.reload_count = 0,					 // Початкове значення
		.alarm_count = period_us,			 // Порогове значення спрацювання
		.flags.auto_reload_on_alarm = false, // Одноразовий режим (без автоматичного перезапуску)
	};
	//  Застосування налаштувань порогу до таймера
	ESP_ERROR_CHECK(gptimer_set_alarm_action(*out_timer, &alarm));
	// 4. Стан готовності
	// Переведення таймера в стан готовності
	ESP_ERROR_CHECK(gptimer_enable(*out_timer));
}

void app_main(void)
{
	setup_led();

	// // Ініціалізуємо таймери ON OFF
	init_single_shot_timer(&timer_on, ON_TIME_US, on_timer_on_alarm);
	init_single_shot_timer(&timer_off, OFF_TIME_US, on_timer_off_alarm);

	ESP_LOGI(TAG, "Start ping-pong: ON=%u us, OFF=%u us, LED GPIO%d",
			 (unsigned)ON_TIME_US, (unsigned)OFF_TIME_US, (int)LED_GPIO);

	// Запускаємо ланцюжок: вмикаємо світлодіод та стартуємо перший таймер
	atomic_store(&led_on, true);
	gpio_set_level(LED_GPIO, 1);
	ESP_ERROR_CHECK(gptimer_start(timer_on));

	while (1)
	{
		// uint64_t raw_on = 0;
		// uint64_t raw_off = 0;
		// gptimer_get_raw_count(timer_on, &raw_on);
		// gptimer_get_raw_count(timer_off, &raw_off);

		// ESP_LOGI(TAG, "cycles=%lu | led=%s | tmr_on=%llu us | tmr_off=%llu us",
		//          (unsigned long)atomic_load(&cycle_count),
		//          atomic_load(&led_on) ? "ON " : "OFF",
		//          (unsigned long long)raw_on,
		//          (unsigned long long)raw_off);

		vTaskDelay(pdMS_TO_TICKS(POLL_PERIOD_MS));
	}
}