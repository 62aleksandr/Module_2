#include <Arduino.h>
#include "config.hpp"

volatile uint32_t endTime = 0;
volatile bool done = true;

void IRAM_ATTR isr()
{
  if (!done)
  { // Фіксуємо тільки перший фронт
    endTime = micros();
    done = true;
  }
}

uint32_t measure(uint8_t pinLevel)
{
  done = false;
  uint32_t startTime = micros();
  digitalWrite(Config::RELAY_PIN, pinLevel);

  while (!done && (micros() - startTime < Config::TIMEOUT_US))
  {
  }

  return done ? (endTime - startTime) : 0;
}

void setup()
{
  Serial.begin(115200);
  delay(1000);
  pinMode(Config::RELAY_PIN, OUTPUT);
  pinMode(Config::SENSE_PIN, INPUT_PULLUP);
  digitalWrite(Config::RELAY_PIN, Config::RELAY_OFF);
  delay(500);

  // Подключаємо обробник переривання до піну SENSE_PIN
  attachInterrupt(digitalPinToInterrupt(Config::SENSE_PIN), isr, CHANGE);

  uint32_t sumOn = 0, sumOff = 0;

  for (int i = 1; i <= 10; i++)
  {
    uint32_t tOn = measure(Config::RELAY_ON);
    delay(100);
    uint32_t tOff = measure(Config::RELAY_OFF);
    delay(100);

    sumOn += tOn;
    sumOff += tOff;
    Serial.printf("#%d | ON: %lu мкс | OFF: %lu мкс\n", i, tOn, tOff);
  }

  Serial.printf("\nСереднє ON:  %.1f мкс (%.2f мс)\n", sumOn / 10.0, sumOn / 10000.0);
  Serial.printf("Середнє OFF: %.1f мкс (%.2f мс)\n", sumOff / 10.0, sumOff / 10000.0);
}

void loop() {}