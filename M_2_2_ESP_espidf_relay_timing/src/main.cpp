#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "esp_timer.h"

class Config
{
public:
  static constexpr gpio_num_t RELAY_PIN = GPIO_NUM_15; // Пін керування реле
  static constexpr gpio_num_t SENSE_PIN = GPIO_NUM_17; // Пін контакту (NO, COM -> GND)
  static constexpr bool RELAY_ON = true;
  static constexpr bool RELAY_OFF = false;
};

volatile int64_t endTime = 0;
volatile bool done = false;

// Обробник переривання (виконується в IRAM)
void IRAM_ATTR isr_handler(void *arg)
{
  if (!done)
  {
    endTime = esp_timer_get_time(); // Аналог micros() у мкс
    done = true;
  }
}

uint64_t measure(uint32_t pinLevel, gpio_int_type_t edge)
{
  done = false;
  gpio_set_intr_type(Config::SENSE_PIN, edge);
  gpio_intr_enable(Config::SENSE_PIN); // Вмикаємо переривання

  int64_t startTime = esp_timer_get_time();
  gpio_set_level(Config::RELAY_PIN, pinLevel);

  // Чекаємо спрацювання (макс. 500 000 мкс = 0.5 с)
  while (!done && (esp_timer_get_time() - startTime < 500000))
  {
    // Активне очікування для максимальної точності
  }

  gpio_intr_disable(Config::SENSE_PIN); // Вимикаємо переривання (аналог detachInterrupt)

  return done ? (uint64_t)(endTime - startTime) : 0;
}

extern "C" void app_main(void)
{
  vTaskDelay(pdMS_TO_TICKS(1000));

  // Спрощене налаштування виходу для реле
  gpio_reset_pin(Config::RELAY_PIN);
  gpio_set_direction(Config::RELAY_PIN, GPIO_MODE_OUTPUT);
  gpio_set_level(Config::RELAY_PIN, 0); // Вимикаємо на старті

  // Спрощене налаштування входу з підтяжкою (INPUT_PULLUP)
  gpio_reset_pin(Config::SENSE_PIN);
  gpio_set_direction(Config::SENSE_PIN, GPIO_MODE_INPUT);
  gpio_set_pull_mode(Config::SENSE_PIN, GPIO_PULLUP_ONLY);

  // Реєстрація сервісу переривань GPIO
  gpio_install_isr_service(0);
  gpio_isr_handler_add(Config::SENSE_PIN, isr_handler, NULL);
  gpio_intr_disable(Config::SENSE_PIN); // Поки що тримаємо вимкненим

  vTaskDelay(pdMS_TO_TICKS(500));

  uint64_t sumOn = 0, sumOff = 0;

  for (int i = 1; i <= 10; i++)
  {
    uint64_t tOn = measure(Config::RELAY_ON, GPIO_INTR_NEGEDGE); // Увімкнення (FALLING)
    vTaskDelay(pdMS_TO_TICKS(100));                              // Пауза 100 мс

    uint64_t tOff = measure(Config::RELAY_OFF, GPIO_INTR_POSEDGE); // Вимкнення (RISING)
    vTaskDelay(pdMS_TO_TICKS(100));                                // Пауза 100 мс

    sumOn += tOn;
    sumOff += tOff;
    printf("#%d | ON: %llu мкс | OFF: %llu мкс\n", i, tOn, tOff);
  }

  printf("\nСереднє ON:  %.1f мкс (%.2f мс)\n", sumOn / 10.0, sumOn / 10000.0);
  printf("Середнє OFF: %.1f мкс (%.2f мс)\n", sumOff / 10.0, sumOff / 10000.0);
}