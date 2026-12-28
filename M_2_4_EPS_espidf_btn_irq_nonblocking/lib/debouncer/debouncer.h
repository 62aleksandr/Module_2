#pragma once

#include <stdbool.h>
#include <stdint.h>

// Перерахування рівнів сигналу замість 0 та 1
typedef enum
{
	LEVEL_LOW = 0,
	LEVEL_HIGH = 1
} level_t;

typedef enum
{
	BTN_EVENT_NONE = 0, // Стабільний стан не змінився (нічого не відбулося)
	BTN_EVENT_PRESSED,	// Кнопку стабільно натиснули
	BTN_EVENT_RELEASED	// Кнопку стабільно відпустили
} btn_event_t;

typedef struct
{
	uint32_t debounce_ms; //  Час фільтрації брязкоту контактів (мс)
	level_t stable_state; // Поточний стабільний стан (0 або 1)
	level_t last_reading; // ПОстаннє зчитане «сире» значення з піна
	uint64_t last_ms;	  // Час останньої зміни стану (мс)
} debouncer_t;

// Инициализация структуры
void debouncer_init(debouncer_t *db, level_t initial_state, uint32_t debounce_ms);

// Обновление состояния
btn_event_t debouncer_update(debouncer_t *db, level_t raw_level, uint64_t now_ms, level_t active_level);