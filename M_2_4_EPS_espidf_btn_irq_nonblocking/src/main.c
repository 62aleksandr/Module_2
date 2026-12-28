#include <stdio.h>
#include <stdbool.h>
#include <stdint.h>

#include "driver/gpio.h"
#include "esp_intr_alloc.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "debouncer.h" // Підключаємо debouncer бібліотеку

#define LED_GPIO GPIO_NUM_14 // Світлодіод
#define BTN_GPIO GPIO_NUM_0	 // Вбудована кнопка BOOT
#define DEBOUNCE_MS 40		 // Затримка антибрязкоту (мс)

static const char *TAG = "2.4-irq-nonblock";

static debouncer_t db; // Екземпляр фільтра дребезгу
static volatile bool btn_irq_active = false;
static bool led_on = false;
static uint32_t press_count = 0;

// Аналог функції millis() для ESP-IDF
static inline uint64_t millis(void)
{
	return (uint64_t)(esp_timer_get_time() / 1000ULL);
}

// Обробник апаратного переривання (ISR)
static void IRAM_ATTR gpio_isr_handler(void *arg)
{
	(void)arg;
	btn_irq_active = true;
}

// Ініціалізація виводу світлодіода
static void setup_led(void)
{
	gpio_reset_pin(LED_GPIO);
	gpio_set_direction(LED_GPIO, GPIO_MODE_OUTPUT);
	gpio_set_level(LED_GPIO, 0);
}

// Налаштування піна кнопки та служби переривань
static void setup_button_irq(void)
{
	gpio_config_t io = {
		.pin_bit_mask = 1ULL << BTN_GPIO,
		.mode = GPIO_MODE_INPUT,
		.pull_up_en = GPIO_PULLUP_ENABLE,
		.pull_down_en = GPIO_PULLDOWN_DISABLE,
		.intr_type = GPIO_INTR_ANYEDGE, // Переривання по обох фронтах
	};
	ESP_ERROR_CHECK(gpio_config(&io));
	ESP_ERROR_CHECK(gpio_install_isr_service(ESP_INTR_FLAG_IRAM));
	ESP_ERROR_CHECK(gpio_isr_handler_add(BTN_GPIO, gpio_isr_handler, NULL));
}

// Неблокуюча обробка подій кнопки через модуль debouncer
static void button_process(void)
{
	// Якщо переривань не було і кнопка в стані спокою — нічого не робимо
	if (!btn_irq_active && db.stable_state == LEVEL_HIGH)
	{
		return;
	}

	level_t raw_level = (level_t)gpio_get_level(BTN_GPIO);
	uint64_t now_ms = millis();

	// Оновлюємо стан фільтра (активний рівень при натисканні = LEVEL_LOW)
	btn_event_t event = debouncer_update(&db, raw_level, now_ms, LEVEL_LOW);

	if (event == BTN_EVENT_PRESSED)
	{
		led_on = !led_on;
		gpio_set_level(LED_GPIO, led_on);
		press_count++;
		ESP_LOGI(TAG, "press #%lu  led=%s",
				 (unsigned long)press_count,
				 led_on ? "ON" : "OFF");
	}
	else if (event == BTN_EVENT_RELEASED)
	{
		// Кнопка стабільно повернулася у відпущений стан — вимикаємо активне опитування
		btn_irq_active = false;
	}
}

void app_main(void)
{
	// Ініціалізуємо структуру фільтра (початковий стан = 1, затримка = 40 мс)
	debouncer_init(&db, LEVEL_HIGH, DEBOUNCE_MS);

	setup_led();
	setup_button_irq();

	ESP_LOGI(TAG, "ready (non-blocking): BTN%d -> LED%d", (int)BTN_GPIO, (int)LED_GPIO);

	while (1)
	{
		button_process();
		vTaskDelay(pdMS_TO_TICKS(10));
	}
}