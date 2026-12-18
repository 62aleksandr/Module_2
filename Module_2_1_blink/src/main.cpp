#include <Arduino.h>
#include <etl/vector.h> // Підключення бібліотеки ETL

class Config
{
public:
  // Пін LED
  static constexpr uint8_t LED_PIN = LED_BUILTIN;

  // Період блимання (мс)
  static constexpr uint32_t BLINK_PERIOD_MS = 500;
};

enum class LedState
{
  Off,
  On
};

class Led
{
public:
  explicit Led(uint8_t pin) : pin_(pin) {}

  void init()
  {
    pinMode(pin_, OUTPUT);
    set(LedState::Off);
  }

  void set(LedState state)
  {
    state_ = state;

    digitalWrite(
        pin_,
        state == LedState::On ? HIGH : LOW);
  }

  LedState state() const
  {
    return state_;
  }

private:
  uint8_t pin_;
  LedState state_{LedState::Off};
};

// Константи часу компіляції
// constexpr uint8_t LED_PIN = LED_BUILTIN;
// constexpr uint32_t BLINK_PERIOD_MS = 500;

// Контейнер etl::vector з максимальною місткістю на 2 об'єкти Led
etl::vector<Led, 2> leds;

void setup()
{
  // Додаємо один об'єкт Led у контейнер
  leds.emplace_back(Config::LED_PIN);  
  // Ініціалізуємо перший (і єдиний) світлодіод у контейнері
  leds[0].init();

}

void loop()
{
  static uint32_t lastToggleTime = 0;

  uint32_t currentTime = millis();

  if ((currentTime - lastToggleTime) >= Config::BLINK_PERIOD_MS)
  {
    lastToggleTime = currentTime;

    // Використовуємо перший елемент контейнера (leds[0])
    if (leds[0].state() == LedState::Off)
    {
      leds[0].set(LedState::On);
    }
    else
    {
      leds[0].set(LedState::Off);
    }
  }

  // Тут можуть працювати інші задачі
}