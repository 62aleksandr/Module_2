// Керування LED за допомогою IRQ + time-based від кнопки

#include <stdio.h>
#include <stdbool.h>

#include "driver/gpio.h"
#include "esp_intr_alloc.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_timer.h"

static const char *TAG = "irq-time-based";

#define LED_GPIO GPIO_NUM_14 // Вбудований світлодіод
#define BTN_GPIO GPIO_NUM_0	 // Вбудована кнопка BOOT
#define DEBOUNCE_MS 40		 // Затримка для фільтрації брязкоту при натисканні

static volatile bool btn_irq_pending = false;
static bool led_on = false;
static uint32_t press_count = 0;

// Обробник апаратного переривання (ISR) від кнопки

static void IRAM_ATTR gpio_isr_handler(void *arg)
{
	(void)arg;
	// uint32_t gpio_num = (uint32_t) arg;
	btn_irq_pending = true;
}

// Ініціалізація виводу світлодіода

static void setup_led(void)
{
	gpio_reset_pin(LED_GPIO);
	gpio_set_direction(LED_GPIO, GPIO_MODE_OUTPUT);
	gpio_set_level(LED_GPIO, 0);
}

// Налаштування піна кнопки та служби переривань GPIO.

static void setup_button_irq(void)
{
	gpio_config_t io = {
		.pin_bit_mask = 1ULL << BTN_GPIO,
		.mode = GPIO_MODE_INPUT,
		.pull_up_en = GPIO_PULLUP_ENABLE,
		.pull_down_en = GPIO_PULLDOWN_DISABLE,
		.intr_type = GPIO_INTR_NEGEDGE,
	};
	ESP_ERROR_CHECK(gpio_config(&io));
	ESP_ERROR_CHECK(gpio_install_isr_service(ESP_INTR_FLAG_IRAM));
	ESP_ERROR_CHECK(gpio_isr_handler_add(BTN_GPIO, gpio_isr_handler, NULL));
}

// Обробка натискання кнопки та фільтрація брязкоту контактів

static void handle_button_if_needed(void)
{
	if (!btn_irq_pending)
	{
		return;
	}

	// Скидаємо прапорець переривання
	btn_irq_pending = false;

	// Отримуємо поточний час у мілісекундах
	int64_t now_ms = esp_timer_get_time() / 1000;
	static int64_t last_press_time_ms = 0;

	// 1. Time-based фільтр: ігноруємо, якщо минуло менше 50 мс
	if ((now_ms - last_press_time_ms) < DEBOUNCE_MS)
	{
		return;
	}

	// 2. Перевіряємо, що кнопка дійсно натиснута (рівень LOW = 0),
	// щоб відсіяти хибний брязкіт у момент відпускання кнопки
	if (gpio_get_level(BTN_GPIO) != 0)
	{
		return;
	}

	// Запам'ятовуємо час успішного натискання
	last_press_time_ms = now_ms;

	// Інвертуємо стан світлодіода (1-ше натискання -> ON, 2-ге -> OFF і т.д.)
	led_on = !led_on;
	gpio_set_level(LED_GPIO, led_on ? 1 : 0);

	press_count++;
	ESP_LOGI(TAG, "press #%lu  led=%s",
			 (unsigned long)press_count,
			 led_on ? "ON" : "OFF");
}

// Головна точка входу в програму

void app_main(void)
{
	setup_led();
	setup_button_irq();

	ESP_LOGI(TAG, "ready: BTN%d -> LED%d", (int)BTN_GPIO, (int)LED_GPIO);

	while (1)
	{
		handle_button_if_needed();
		vTaskDelay(pdMS_TO_TICKS(10));
	}
}
