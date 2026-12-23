#include <Arduino.h>

namespace Config
{
  // Піни світлодіодів
  constexpr uint8_t LED1_PIN = 18;
  // Періоди блимання (мс)
  constexpr uint32_t LED1_PERIOD_MS = 200;

} // namespace Config

enum class LedState
{
  Off,
  On
};

// Клас відповідає ТІЛЬКИ за стан та керування піном (без таймерів)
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
    digitalWrite(pin_, state == LedState::On ? HIGH : LOW);
  }

  void toggle()
  {
    set(state_ == LedState::Off ? LedState::On : LedState::Off);
  }

  LedState state() const
  {
    return state_;
  }

private:
  uint8_t pin_;
  LedState state_{LedState::Off};
};

// Окрема функція для неблокуючого оновлення одного світлодіода
void updateLed(Led &led, uint32_t &lastToggleTime, uint32_t periodMs, uint32_t currentTime)
{
  if ((currentTime - lastToggleTime) >= periodMs)
  {
    lastToggleTime = currentTime;
    led.toggle();
  }
}

// Об'єкти світлодіодів
Led led1(Config::LED1_PIN);

void setup()
{
  led1.init();
}

void loop()
{
  static uint32_t lastTime1 = 0;
  uint32_t currentTime = millis();
  updateLed(led1, lastTime1, Config::LED1_PERIOD_MS, currentTime);
}