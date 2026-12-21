#include <Arduino.h>

constexpr int BUTTON_PIN = 0;        // GPIO0 (button, use INPUT_PULLUP)
constexpr int LED_PIN = LED_BUILTIN; // GPIO16 (LED)

constexpr int BLINK_DELAY_MS = 500;

volatile bool button_pressed = false;
// Interrupt Service Routine (ISR) for button press

void IRAM_ATTR button_isr()
{

  button_pressed = (digitalRead(BUTTON_PIN) == LOW);
}

void setup()
{
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  pinMode(LED_PIN, OUTPUT);
  attachInterrupt(digitalPinToInterrupt(BUTTON_PIN),
                  button_isr,
                  CHANGE);
}

void loop()
{
  while (!button_pressed)
  {
  }

  digitalWrite(LED_PIN, HIGH);
  delay(BLINK_DELAY_MS);

  digitalWrite(LED_PIN, LOW);
  delay(BLINK_DELAY_MS);
}