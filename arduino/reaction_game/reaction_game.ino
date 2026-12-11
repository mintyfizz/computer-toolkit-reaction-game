// Five-round reaction game for the classic Arduino / ELEGOO Uno R3.
// Check these assignments against the board before uploading. D0 and D1 are
// reserved for USB serial. LCD uses the HD44780 parallel 4-bit interface.
#include <Arduino.h>
#include <LiquidCrystal.h>

// Set a button's ACTIVE_LOW to false for an external pull-down and press to 5V.
const byte P1_PIN = 2, P2_PIN = 4;
const bool P1_ACTIVE_LOW = false, P2_ACTIVE_LOW = false;
const byte LCD_RS = 12, LCD_E = 11;
const byte LCD_D4 = 6, LCD_D5 = 7, LCD_D6 = 8, LCD_D7 = 9;
const byte BUZZER_PIN = 13, LIGHT_PIN = A0, SOUND_PIN = A1;
const bool ACTIVE_BUZZER = true;  // true for a DC active buzzer; false for a passive piezo

const byte ROUNDS = 5;
const int CLAP_THRESHOLD = 250;  // A1 peak-to-peak ADC counts in a short window.
const uint32_t CLAP_WINDOW_MS = 15, CLAP_QUIET_MS = 120;
const uint32_t ROUND_TIMEOUT_MS = 2000;
const uint32_t NO_PRESS = UINT32_MAX;  // A real press may be sampled at 0 ms.
const uint32_t DEBOUNCE_MS = 18, RESULT_MS = 1200, BEEP_MS = 250;
const uint32_t SOUND_WINDOW_MS = 50, TELEMETRY_MS = 250;

LiquidCrystal lcd(LCD_RS, LCD_E, LCD_D4, LCD_D5, LCD_D6, LCD_D7);

struct Button {
  byte pin;
  bool activeLow, rawDown, down;
  uint32_t changedAt;

  Button(byte inputPin, bool low) : pin(inputPin), activeLow(low) {}

  bool readDown() const {
    return digitalRead(pin) == (activeLow ? LOW : HIGH);
  }

  void begin() {
    pinMode(pin, activeLow ? INPUT_PULLUP : INPUT);
    rawDown = down = readDown();
    changedAt = millis();
  }

  // Debounce the transition but retain the first timestamp of the stable edge.
  bool pressed(uint32_t now) {
    bool sample = readDown();
    if (sample != rawDown) {
      rawDown = sample;
      changedAt = now;
    }
    if (rawDown == down || now - changedAt < DEBOUNCE_MS) return false;
    down = rawDown;
    return down;
  }
};

Button p1(P1_PIN, P1_ACTIVE_LOW), p2(P2_PIN, P2_ACTIVE_LOW);
enum GameState { READY, RELEASE_TO_START, WAIT_FOR_CUE, REACT, SHOW_TIMES, FEEDBACK, FINISHED };
GameState state = READY;
bool clapMode = false;
uint32_t clapTotal = 0, clapWindowAt = 0, lastSoundAt = 0;
int clapMin = 1023, clapMax = 0;
byte roundsPlayed = 0, roundWinner = 0;
byte p1Wins = 0, p2Wins = 0;
uint32_t p1Ms = NO_PRESS, p2Ms = NO_PRESS;
uint32_t bestMs = 0, phaseAt = 0, waitMs = 0, cueAt = 0;
bool buzzing = false, skipBuzzerNoise = false;

uint32_t soundWindowAt = 0, reportAt = 0;
int soundMin = 1023, soundMax = 0, loudestSwing = 0;
bool haveSoundWindow = false;

void screen(const __FlashStringHelper *top, const __FlashStringHelper *bottom) {
  lcd.clear();
  lcd.print(top);
  lcd.setCursor(0, 1);
  lcd.print(bottom);
}

void menu() {
  screen(F("Choose game"), F("P1 Duel  P2 Clap"));
  state = READY;
}

void startGame(bool useClap) {
  clapMode = useClap;
  clapTotal = 0;
  roundsPlayed = p1Wins = p2Wins = 0;
  bestMs = 0;
  randomSeed(micros());  // The player's start time changes the sequence.
  Serial.println(clapMode ? F("{\"event\":\"game_start\",\"mode\":\"clap\"}") :
                            F("{\"event\":\"game_start\",\"mode\":\"duel\"}"));
  screen(F("Release buttons"), F("to begin"));
  state = RELEASE_TO_START;
}

void prepareRound() {
  p1Ms = p2Ms = NO_PRESS;
  roundWinner = 0;
  lcd.clear();
  lcd.print(F("Round "));
  lcd.print(roundsPlayed + 1);
  lcd.print('/');
  lcd.print(ROUNDS);
  lcd.setCursor(0, 1);
  lcd.print(clapMode ? F("Clap after GO!") : F("Wait for beep..."));
  waitMs = random(2000L, 5001L);
  phaseAt = millis();
  state = WAIT_FOR_CUE;
}

void giveCue() {
  if (clapMode) {
    // A visual cue keeps the game's own buzzer out of the microphone.
    screen(F("GO!"), F("Clap now"));
    cueAt = millis();
    clapMin = 1023;
    clapMax = 0;
    clapWindowAt = cueAt;
    state = REACT;
    return;
  }
  cueAt = millis();
  if (ACTIVE_BUZZER) digitalWrite(BUZZER_PIN, HIGH);
  else tone(BUZZER_PIN, 2200);
  buzzing = skipBuzzerNoise = true;
  screen(F("GO!"), F("Press now"));
  state = REACT;
}

void updateBuzzer(uint32_t now) {
  if (buzzing && now - cueAt >= BEEP_MS) {
    if (ACTIVE_BUZZER) digitalWrite(BUZZER_PIN, LOW);
    else noTone(BUZZER_PIN);
    buzzing = false;
  }
  if (skipBuzzerNoise && now - cueAt >= BEEP_MS + 120) {
    skipBuzzerNoise = false;
  }
}

void feedback() {
  phaseAt = millis();
  state = FEEDBACK;
}

void printTime(uint32_t timeMs) {
  if (timeMs == NO_PRESS) {
    lcd.print(F("--"));
  } else {
    lcd.print(timeMs);
    lcd.print(F(" ms"));
  }
}

void writeJsonTime(uint32_t timeMs) {
  if (timeMs == NO_PRESS) Serial.print(F("null"));
  else Serial.print(timeMs);
}

void capturePress(bool pressed, uint32_t edgeAt, uint32_t &firstMs) {
  const uint32_t elapsed = edgeAt - cueAt;
  if (pressed && firstMs == NO_PRESS && elapsed <= ROUND_TIMEOUT_MS) firstMs = elapsed;
}

void recordRound(byte winner, uint32_t winningMs) {
  ++roundsPlayed;
  if (winner == 1) ++p1Wins;
  else ++p2Wins;
  if (roundsPlayed == 1 || winningMs < bestMs) bestMs = winningMs;
  Serial.print(F("{\"event\":\"round\",\"mode\":\"duel\",\"round\":"));
  Serial.print(roundsPlayed);
  Serial.print(F(",\"winner\":\"P"));
  Serial.print(winner);
  Serial.print(F("\",\"p1_ms\":"));
  writeJsonTime(p1Ms);
  Serial.print(F(",\"p2_ms\":"));
  writeJsonTime(p2Ms);
  Serial.println('}');
}

void showTimes() {
  // NO_PRESS is larger than every valid time, so one reply wins by default.
  if (p1Ms != p2Ms) {
    roundWinner = p1Ms < p2Ms ? 1 : 2;
    recordRound(roundWinner, roundWinner == 1 ? p1Ms : p2Ms);
  } else {
    Serial.println(p1Ms == NO_PRESS ? F("NO_RESPONSE") : F("TIE"));
  }
  lcd.clear();
  lcd.print(F("P1: "));
  printTime(p1Ms);
  lcd.setCursor(0, 1);
  lcd.print(F("P2: "));
  printTime(p2Ms);
  phaseAt = millis();
  state = SHOW_TIMES;
}

void showRoundResult() {
  if (!roundWinner) {
    screen(p1Ms == NO_PRESS ? F("No response!") : F("Same time!"), F("Replay round"));
  } else {
    lcd.clear();
    lcd.print(F("Round "));
    lcd.print(roundsPlayed);
    lcd.print(F(": P"));
    lcd.print(roundWinner);
    lcd.print(F(" wins"));
    lcd.setCursor(0, 1);
    printTime(roundWinner == 1 ? p1Ms : p2Ms);
  }
  feedback();
}

void clapResult(uint32_t ms) {
  ++roundsPlayed;
  clapTotal += ms;
  if (roundsPlayed == 1 || ms < bestMs) bestMs = ms;
  lcd.clear();
  lcd.print(F("Clap round "));
  lcd.print(roundsPlayed);
  lcd.setCursor(0, 1);
  printTime(ms);
  Serial.print(F("{\"event\":\"round\",\"mode\":\"clap\",\"round\":"));
  Serial.print(roundsPlayed);
  Serial.print(F(",\"ms\":"));
  Serial.print(ms);
  Serial.println('}');
  feedback();
}

bool sampleClap(int value, uint32_t now) {
  if (now - clapWindowAt >= CLAP_WINDOW_MS) {
    clapMin = clapMax = value;
    clapWindowAt = now;
  }
  if (value < clapMin) clapMin = value;
  if (value > clapMax) clapMax = value;
  if (clapMax - clapMin < CLAP_THRESHOLD) return false;
  const bool onset = now - lastSoundAt >= CLAP_QUIET_MS;
  lastSoundAt = now;
  return onset;
}

void finishGame() {
  phaseAt = millis();
  if (clapMode) {
    const uint32_t average = (clapTotal + roundsPlayed / 2) / roundsPlayed;
    lcd.clear();
    lcd.print(F("Best: "));
    printTime(bestMs);
    lcd.setCursor(0, 1);
    lcd.print(F("Avg: "));
    printTime(average);
    Serial.print(F("{\"event\":\"game_end\",\"mode\":\"clap\",\"best_ms\":"));
    Serial.print(bestMs);
    Serial.print(F(",\"avg_ms\":"));
    Serial.print(average);
    Serial.println('}');
    state = FINISHED;
    return;
  }
  const byte winner = p1Wins > p2Wins ? 1 : 2;  // Five scored rounds, each with a winner.
  lcd.clear();
  lcd.print('P');
  lcd.print(winner);
  lcd.print(F(" wins game "));
  lcd.print(winner == 1 ? p1Wins : p2Wins);
  lcd.print('-');
  lcd.print(winner == 1 ? p2Wins : p1Wins);
  lcd.setCursor(0, 1);
  lcd.print(F("Best: "));
  printTime(bestMs);
  Serial.print(F("{\"event\":\"game_end\",\"mode\":\"duel\",\"winner\":\"P"));
  Serial.print(winner);
  Serial.print(F("\",\"p1_wins\":"));
  Serial.print(p1Wins);
  Serial.print(F(",\"p2_wins\":"));
  Serial.print(p2Wins);
  Serial.print(F(",\"best_ms\":"));
  Serial.print(bestMs);
  Serial.println('}');
  state = FINISHED;
}

void updateGame(uint32_t now, bool press1, bool press2, bool clap) {
  const bool released = !p1.rawDown && !p1.down && !p2.rawDown && !p2.down;
  switch (state) {
    case READY:
    case FINISHED:
      if (press1 || press2) startGame(!press1 && press2);
      else if (state == FINISHED && now - phaseAt >= 4000) menu();
      break;
    case RELEASE_TO_START:
      if (released) prepareRound();
      break;
    case WAIT_FOR_CUE:
      if (clapMode ? clap : (press1 || press2)) {
        Serial.println(F("FALSE_START"));
        screen(F("Too early!"), clapMode ? F("Replay round") : F("Release to retry"));
        feedback();
      } else if (released && now - phaseAt >= waitMs && (!clapMode || now - lastSoundAt >= CLAP_QUIET_MS)) {
        // Withhold the cue if an early press is still being debounced.
        giveCue();
      }
      break;
    case REACT:
      if (clapMode) {
        const uint32_t elapsed = now - cueAt;
        if (clap && elapsed <= ROUND_TIMEOUT_MS) clapResult(elapsed);
        else if (elapsed >= ROUND_TIMEOUT_MS) {
          screen(F("No clap!"), F("Replay round"));
          Serial.println(F("NO_RESPONSE"));
          feedback();
        }
        break;
      }
      capturePress(press1, p1.changedAt, p1Ms);
      capturePress(press2, p2.changedAt, p2Ms);
      // Let an edge at the deadline finish debouncing. Later edges still fail capturePress.
      if ((p1Ms != NO_PRESS && p2Ms != NO_PRESS) ||
          now - cueAt >= ROUND_TIMEOUT_MS + DEBOUNCE_MS) showTimes();
      break;
    case SHOW_TIMES:
      if (now - phaseAt >= RESULT_MS) showRoundResult();
      break;
    case FEEDBACK:
      if (now - phaseAt < RESULT_MS) break;
      if (roundsPlayed == ROUNDS) finishGame();
      else if (released) prepareRound();
      break;
  }
}

void sampleSensors(uint32_t now, int value) {
  if (skipBuzzerNoise) {
    // Drop partial microphone windows that overlap the game's own buzzer.
    soundMin = 1023;
    soundMax = 0;
    soundWindowAt = now;
  } else {
    if (value < soundMin) soundMin = value;
    if (value > soundMax) soundMax = value;
    if (now - soundWindowAt >= SOUND_WINDOW_MS) {
      int swing = soundMax - soundMin;
      if (swing > loudestSwing) loudestSwing = swing;
      haveSoundWindow = true;
      soundMin = 1023;
      soundMax = 0;
      soundWindowAt = now;
    }
  }

  // Prioritize gameplay. Defer telemetry if the USB serial buffer is busy.
  if (now - reportAt < TELEMETRY_MS || Serial.availableForWrite() < 30) return;
  reportAt = now;
  analogRead(LIGHT_PIN);
  int light = analogRead(LIGHT_PIN);
  analogRead(SOUND_PIN);  // Settle the ADC after changing channels.
  Serial.print(F("LIGHT:"));
  Serial.println(light);
  if (haveSoundWindow) {
    Serial.print(F("SOUND:"));
    Serial.println(loudestSwing);
    haveSoundWindow = false;
    loudestSwing = 0;
  }
}

void setup() {
  Serial.begin(9600);
  p1.begin();
  p2.begin();
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);
  lcd.begin(16, 2);
  menu();
  soundWindowAt = reportAt = millis();
  Serial.println(F("READY"));
}

void loop() {
  uint32_t now = millis();
  bool press1 = p1.pressed(now);
  bool press2 = p2.pressed(now);
  updateBuzzer(now);
  const int sound = analogRead(SOUND_PIN);
  const bool clap = clapMode && sampleClap(sound, now);
  updateGame(now, press1, press2, clap);
  sampleSensors(now, sound);
}
