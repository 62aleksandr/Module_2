#include <stdint.h>
#include "driver/gpio.h" // Потрібно для константи GPIO_NUM_14
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"

static const char *TAG = "bare-registers";

#define LED_PIN GPIO_NUM_14 // Змінюємо номер піна (від 0 до 31)

// 1. Адреси налаштування маршрутизації (IO_MUX та GPIO Matrix)
#define IO_MUX_PIN_ADDR ((volatile uint32_t *)(0x60009004 + 4 * (uint32_t)LED_PIN))
#define GPIO_FUNC_OUT_SEL_ADDR ((volatile uint32_t *)(0x60004554 + 4 * (uint32_t)LED_PIN))

// 2. Адреси керування станом піна
#define GPIO_ENABLE_W1TS_ADDR ((volatile uint32_t *)0x60004024)
#define GPIO_OUT_W1TS_ADDR ((volatile uint32_t *)0x60004008)
#define GPIO_OUT_W1TC_ADDR ((volatile uint32_t *)0x6000400C)

void app_main(void)
{
	// КРОК 1: Налаштування мультиплексора IO_MUX для вибраного піна
	// Біти [14:12] (MCU_SEL) = 1 -> перемикаємо ніжку в режим роботи через GPIO Matrix
	// Біти [11:10] (FUN_DRV) = 2 -> стандартна навантажувальна здатність (20 мА)
	*IO_MUX_PIN_ADDR = (1UL << 12) | (2UL << 10);

	// КРОК 2: Налаштування матриці GPIO Matrix для вибраного піна
	// Значення 0x100 (256) -> з'єднуємо пін зі звичайним регістром виводу GPIO_OUT
	*GPIO_FUNC_OUT_SEL_ADDR = 0x100;

	// КРОК 3: Вмикаємо вихідний каскад (дозволяємо піну видавати напругу назовні)
	*GPIO_ENABLE_W1TS_ADDR = (1UL << (uint32_t)LED_PIN);

	ESP_LOGI(TAG, "Старт блимання GPIO %d повністю через регістри", (int)LED_PIN);

	while (1)
	{
		// Вмикаємо світлодіод (запис 1 у біт регістра Set)
		*GPIO_OUT_W1TS_ADDR = (1UL << (uint32_t)LED_PIN);
		vTaskDelay(pdMS_TO_TICKS(500));

		// Вимикаємо світлодіод (запис 1 у біт регістра Clear)
		*GPIO_OUT_W1TC_ADDR = (1UL << (uint32_t)LED_PIN);
		vTaskDelay(pdMS_TO_TICKS(500));
	}
}