// Керування LED за допомогою IRQ від кнопки

#include <stdio.h>
#include <stdbool.h>

#include "driver/gpio.h"
#include "esp_intr_alloc.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "irq-delay";

#define LED_GPIO GPIO_NUM_14 // Вбудований світлодіод
#define BTN_GPIO GPIO_NUM_0	 // Вбудована кнопка BOOT
#define DEBOUNCE_MS 40		 // Затримка для фільтрації брязкоту при натисканні
#define RELEASE_GUARD_MS 40	 // Затримка для фільтрації брязкоту при відпусканні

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

// Налаштування піна кнопки та служби переривань GPIO
static void setup_button_irq(void)
{
	gpio_config_t io = {
		.pin_bit_mask = 1ULL << BTN_GPIO,
		.mode = GPIO_MODE_INPUT,
		.pull_up_en = GPIO_PULLUP_ENABLE,
		.pull_down_en = GPIO_PULLDOWN_DISABLE,
		.intr_type = GPIO_INTR_NEGEDGE,
	};
	// Застосовує налаштування піна
	ESP_ERROR_CHECK(gpio_config(&io));
	// Ініціалізує загальний сервіс переривань GPIO
	ESP_ERROR_CHECK(gpio_install_isr_service(ESP_INTR_FLAG_IRAM));
	// Прив'язує функцію-обробник (gpio_isr_handler) до конкретного піна кнопки
	ESP_ERROR_CHECK(gpio_isr_handler_add(BTN_GPIO, gpio_isr_handler, NULL));
}

// Обробка натискання кнопки та фільтрація брязкоту контактів.

static void handle_button_if_needed(void)
{
	if (!btn_irq_pending)
	{
		return;
	}

	// Чекаємо завершення брязкоту контактів при натисканні
	vTaskDelay(pdMS_TO_TICKS(DEBOUNCE_MS));

	// Скидаємо прапорець ТІЛЬКИ ПІСЛЯ того, як брязкіт вщух
	btn_irq_pending = false;

	// Перевіряємо, чи кнопка досі затиснута (це також відсіє брязкіт при відпусканні)
	if (gpio_get_level(BTN_GPIO) != 0)
	{
		return;
	}

	// Перемикаємо світлодіод та оновлюємо статистику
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
