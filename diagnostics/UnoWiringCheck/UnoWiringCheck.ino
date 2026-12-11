// Guided wiring check for Thomas's reaction game, using a classic Uno R3.
// Before upload, save the game source. With USB and other power disconnected,
// photograph and unplug external jumpers from D0/RX and D1/TX at the Uno.
// Those pins carry USB serial. Leave the loose ends clear of other contacts.
// The scan uses input mode and weak pull-ups. It never sets a scanned pin to OUTPUT.
// A missing match can also mean a disconnected wire or too little signal change.
// Use one serial monitor at 9600 baud. Reset the Uno to repeat the checks.

#include <Arduino.h>

const uint8_t signalPins[] = {2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12,
                              A0, A1, A2, A3, A4, A5};
const uint8_t signalCount = sizeof(signalPins) / sizeof(signalPins[0]);
const uint8_t analogPins[] = {A0, A1, A2, A3, A4, A5};
const uint8_t analogCount = sizeof(analogPins) / sizeof(analogPins[0]);
const uint32_t allSignals = (1UL << signalCount) - 1;
const uint8_t sampleCount = 16;
const unsigned long actionTimeMs = 3500;

uint32_t button1, button2;
uint8_t lightPins, knobPins;

struct Range {
  int low = 1023;
  int high = 0;

  void include(int value) {
    if (value < low) low = value;
    if (value > high) high = value;
  }

  // Positive = active condition is higher. Negative = active is lower.
  // Overlapping observed ranges have zero separation.
  int gapTo(const Range &active) const {
    if (active.low > high) return active.low - high;
    if (active.high < low) return active.high - low;
    return 0;
  }
};

void printPin(uint8_t pin) {
  if (pin >= A0) {
    Serial.print('A');
    Serial.print(pin - A0);
  } else {
    Serial.print('D');
    Serial.print(pin);
  }
}

void setModes(const uint8_t *pins, uint8_t count, uint8_t mode) {
  for (uint8_t i = 0; i < count; ++i) pinMode(pins[i], mode);
}

uint32_t testButton(uint8_t number) {
  // Masks retain only pins that read the same way throughout every window
  // of the same kind. Supports both active-low and active-high wiring.
  uint32_t alwaysHigh[2] = {allSignals, allSignals};
  uint32_t alwaysLow[2] = {allSignals, allSignals};
  Serial.println();
  Serial.print(F("Testing button "));
  Serial.print(number);
  Serial.println(F(". Leave the other button alone."));
  for (uint8_t step = 0; step < 5; ++step) {
    uint8_t pressed = step % 2;
    if (pressed) {
      Serial.print(F("PRESS and HOLD button "));
      Serial.println(number);
    } else {
      Serial.println(F("RELEASE both buttons."));
    }
    delay(actionTimeMs);
    for (uint8_t sample = 0; sample < sampleCount; ++sample) {
      uint32_t levels = 0;
      for (uint8_t i = 0; i < signalCount; ++i) {
        if (digitalRead(signalPins[i]) == HIGH) levels |= 1UL << i;
      }
      alwaysHigh[pressed] &= levels;
      alwaysLow[pressed] &= ~levels;
      delay(10);
    }
  }
  return (alwaysHigh[0] & alwaysLow[1]) | (alwaysLow[0] & alwaysHigh[1]);
}

uint8_t testAnalog(bool knob) {
  Range raw[2][analogCount];
  Range biased[2][analogCount];
  Serial.println();
  if (knob) {
    Serial.println(F("Optional LCD contrast knob check. Keep the light steady."));
    Serial.println(F("Remember the starting position. To skip, leave the knob alone."));
  } else {
    Serial.println(F("Light sensor check. Keep the knob and buttons still."));
  }
  for (uint8_t step = 0; step < 5; ++step) {
    uint8_t active = step % 2;
    if (knob) {
      Serial.println(active ? F("Turn knob to a different position and hold it.")
                            : F("Return knob to its starting position and hold it."));
    } else {
      Serial.println(active ? F("COVER the photoresistor and hold.")
                            : F("UNCOVER the photoresistor and hold."));
    }
    delay(actionTimeMs);
    // Floating ADC pins can mirror a nearby signal. Compare readings first
    // with no pull-up, then with the Uno's weak internal pull-ups enabled.
    for (uint8_t bias = 0; bias < 2; ++bias) {
      setModes(analogPins, analogCount, bias ? INPUT_PULLUP : INPUT);
      delay(15);
      for (uint8_t sample = 0; sample < sampleCount; ++sample) {
        for (uint8_t i = 0; i < analogCount; ++i) {
          analogRead(analogPins[i]);  // Allow the ADC to settle after switching.
          int value = analogRead(analogPins[i]);
          (bias ? biased[active][i] : raw[active][i]).include(value);
        }
        delay(7);
      }
    }
    setModes(analogPins, analogCount, INPUT);
  }

  uint8_t matches = 0;
  Serial.println(F("Pin   raw baseline range   raw changed range"));
  for (uint8_t i = 0; i < analogCount; ++i) {
    printPin(analogPins[i]);
    for (uint8_t active = 0; active < 2; ++active) {
      Serial.print(F("    "));
      Serial.print(raw[active][i].low);
      Serial.print('-');
      Serial.print(raw[active][i].high);
    }
    int rawGap = raw[0][i].gapTo(raw[1][i]);
    int biasGap = biased[0][i].gapTo(biased[1][i]);
    if ((rawGap >= 30 && biasGap >= 8) || (rawGap <= -30 && biasGap <= -8)) {
      matches |= 1U << i;
      Serial.print(F("    candidate"));
    }
    Serial.println();
  }
  return matches;
}

void printMatches(const __FlashStringHelper *label, uint32_t mask,
                  const uint8_t *pins, uint8_t count) {
  Serial.print(label);
  if (!mask) {
    Serial.println(F(" no repeatable match"));
    return;
  }
  for (uint8_t i = 0; i < count; ++i) {
    if (mask & (1UL << i)) {
      Serial.print(' ');
      printPin(pins[i]);
    }
  }
  if (mask & (mask - 1)) Serial.print(F("  (ambiguous, trace the wire)"));
  Serial.println();
}

void summary() {
  Serial.println(F("\n--- WIRING SUMMARY: candidate pins ---"));
  printMatches(F("Button 1:"), button1, signalPins, signalCount);
  printMatches(F("Button 2:"), button2, signalPins, signalCount);
  printMatches(F("Light sensor:"), lightPins, analogPins, analogCount);
  printMatches(F("Contrast knob (if connected to an ADC pin):"), knobPins, analogPins, analogCount);
  if (button1 & button2) Serial.println(F("Buttons share a candidate. Repeat with one button at a time."));
  if (lightPins & knobPins) Serial.println(F("Light and knob share a candidate. Trace it before using it."));
  Serial.println(F("D13 buzzer: reported by you, untested. D0/D1: USB serial."));
  Serial.println(F("Trace LCD RS, E, D4-D7 and the power rails with power off."));
  Serial.println(F("RESET repeats the check."));
}

void setup() {
  Serial.begin(9600);
  pinMode(13, INPUT);
  delay(2000);
  Serial.println(F("UNO R3 WIRING CHECK | 9600 baud"));
  Serial.println(F("Choose which button is 1 and which is 2. Keep that order."));
  Serial.println(F("Follow each prompt and hold until the next one. Leave absent parts alone."));
  delay(4000);
  setModes(signalPins, signalCount, INPUT_PULLUP);
  button1 = testButton(1);
  button2 = testButton(2);
  setModes(signalPins, signalCount, INPUT);
  lightPins = testAnalog(false);
  knobPins = testAnalog(true);
}

void loop() {
  summary();
  delay(15000);
}
