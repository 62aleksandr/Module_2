#include "debouncer.h"

void debouncer_init(debouncer_t *db, level_t initial_state, uint32_t debounce_ms)
{
	db->debounce_ms = debounce_ms;
	db->stable_state = initial_state;
	db->last_reading = initial_state;
	db->last_ms = 0;
}

/**
 * @brief Неблокуюча перевірка натискання кнопки без використання delay.
 */
btn_event_t debouncer_update(debouncer_t *db, level_t raw_level, uint64_t now_ms, level_t active_level)
{
	btn_event_t event = BTN_EVENT_NONE;

	// Якщо «сирий» сигнал змінився — перезапускаємо таймер брязкоту
	if (raw_level != db->last_reading)
	{
		db->last_ms = now_ms;
		db->last_reading = raw_level; // Обов'язково оновлюємо останнє зчитане значення!
	}

	// Якщо сигнал тримається стабільно довше за час debounce_ms
	if ((now_ms - db->last_ms) > db->debounce_ms)
	{
		// І він відрізняється від попереднього підтвердженого стану
		if (raw_level != db->stable_state)
		{
			db->stable_state = raw_level;

			if (db->stable_state == active_level)
			{
				event = BTN_EVENT_PRESSED; // Зафіксовано натискання
			}
			else
			{
				event = BTN_EVENT_RELEASED; // Зафіксовано відпускання
			}
		}
	}

	return event;
}