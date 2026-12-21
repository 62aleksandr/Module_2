#pragma once

#include "driver/gpio.h"

namespace Config
{
	inline constexpr gpio_num_t RELAY_PIN = GPIO_NUM_15; // Пін керування реле
	inline constexpr gpio_num_t SENSE_PIN = GPIO_NUM_17; // Пін контакту (NO, COM -> GND)

	inline constexpr uint32_t RELAY_ON = 1;
	inline constexpr uint32_t RELAY_OFF = 0;
	inline constexpr uint32_t TIMEOUT_US = 500000; // Таймаут вимірювання (500 мс)
}