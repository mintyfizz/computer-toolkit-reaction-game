// ELEGOO / Arduino Uno R3. A0 = light divider, A1 = sound module AO.
// Open one 9600-baud serial monitor. Press RESET to repeat the guided test.
// This sketch reads the sensors and sends text over USB.
#include <Arduino.h>

const uint16_t windowMs = 50;
const uint8_t windowsPerPhase = 60;

struct Reading {
  int lightAverage;
  int soundAverage;
  int soundPeakToPeak;
};

const char *const labels[] = {"QUIET", "COVERED", "UNCOVERED", "CLAPS", "QUIET AGAIN"};
Reading results[5];

void samplePhase(uint8_t phase) {
  long lightSum = 0;
  unsigned long soundSum = 0, soundCount = 0;
  int largestSwing = 0;
  for (uint8_t window = 0; window < windowsPerPhase; ++window) {
    analogRead(A0);  // Discard the first conversion after switching channels.
    lightSum += analogRead(A0);
    analogRead(A1);
    int smallest = 1023, largest = 0;
    unsigned long start = millis();
    do {
      int value = analogRead(A1);
      if (value < smallest) smallest = value;
      if (value > largest) largest = value;
      soundSum += value;
      ++soundCount;
    } while (millis() - start < windowMs);
    if (largest - smallest > largestSwing) largestSwing = largest - smallest;
  }
  results[phase].lightAverage = lightSum / windowsPerPhase;
  results[phase].soundAverage = soundSum / soundCount;
  results[phase].soundPeakToPeak = largestSwing;
  Serial.print(F("LIGHT:"));  // Supported by the reaction-game Node-RED flow.
  Serial.println(results[phase].lightAverage);
}

void setup() {
  Serial.begin(9600);
  delay(2000);
  Serial.println(F("A0 light + A1 sound test. Follow each prompt until it changes."));
  for (uint8_t phase = 0; phase < 5; ++phase) {
    switch (phase) {
      case 0: Serial.println(F("Leave the light sensor uncovered. Keep quiet.")); break;
      case 1: Serial.println(F("Cover only the light sensor. Keep quiet and hold.")); break;
      case 2: Serial.println(F("Uncover the light sensor. Keep quiet.")); break;
      case 3: Serial.println(F("Clap repeatedly near the microphone. Keep the light steady.")); break;
      case 4: Serial.println(F("Stop clapping. Keep the light steady.")); break;
    }
    delay(1500);
    samplePhase(phase);
  }
  Serial.println(F("\nRESULTS: ADC counts"));
  Serial.println(F("phase | A0 light average | A1 sound average | A1 sound swing"));
  for (uint8_t phase = 0; phase < 5; ++phase) {
    Serial.print(labels[phase]);
    Serial.print(F(" | ")); Serial.print(results[phase].lightAverage);
    Serial.print(F(" | ")); Serial.print(results[phase].soundAverage);
    Serial.print(F(" | ")); Serial.println(results[phase].soundPeakToPeak);
  }
  Serial.println(F("Sound swing = largest peak-to-peak change in any 50 ms window."));
  Serial.println(F("Press RESET to run again."));
}

void loop() {}
