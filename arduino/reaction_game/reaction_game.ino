#include <LiquidCrystal.h>

LiquidCrystal lcd(12, 11, 6, 7, 8, 9);
const int P1_PIN = 2;
const int P2_PIN = 4;
const bool P1_ACTIVE_LOW = false;
const bool P2_ACTIVE_LOW = false;
const int BUZZER_PIN = 13;
const bool ACTIVE_BUZZER = true;
const int LIGHT_PIN = A0;
const int MIN_LIGHT = 200;
const int SOUND_PIN = A1;

const int ROUNDS = 5;
const int DEBOUNCE_MS = 18;
const int TIME_LIMIT_MS = 2000;  // Two seconds to react after GO.
const int CLAP_THRESHOLD = 250;  // Minimum change in the mic reading over 15 ms.
const int NO_PRESS = TIME_LIMIT_MS + 1;

bool clapMode = false;
int roundsPlayed = 0;
int p1Wins = 0;
int p2Wins = 0;
int bestTime = 0;
int totalClapTime = 0;

uint32_t now;
bool p1Pressed;
bool p2Pressed;
bool clapped;
int p1Time;
int p2Time;

void setup() {
  Serial.begin(9600);
  lcd.begin(16, 2);
  setupInputs();
  showMenu();
  Serial.println("READY");
}

// False starts and retries don't count towards the five rounds.
void loop() {
  chooseGame();
  resetScore();
  sendGameStart();
  showMessage("Release buttons", "to begin");

  while (roundsPlayed < ROUNDS) {
    waitForRelease();
    showRoundNumber();

    if (startedTooEarly()) {
      showFalseStart();
    } else if (clapMode) {
      playClapRound();
    } else {
      playDuelRound();
    }

    waitWithSensors(1200);
  }

  showFinalScore();
}

void resetScore() {
  roundsPlayed = 0;
  p1Wins = 0;
  p2Wins = 0;
  bestTime = 0;
  totalClapTime = 0;
}

void countRound(int reactionTime) {
  roundsPlayed++;
  if (roundsPlayed == 1 || reactionTime < bestTime) {
    bestTime = reactionTime;
  }
}

int readLightLevel() {
  analogRead(LIGHT_PIN);
  int level = analogRead(LIGHT_PIN);
  analogRead(SOUND_PIN);
  return level;
}

// P1 starts Duel and P2 starts Clap once there is enough light.
void chooseGame() {
  bool blocked = false;
  uint32_t lastCheck = millis() - 100;
  bool showingScore = roundsPlayed == ROUNDS;
  uint32_t start = millis();

  while (true) {
    readInputs();
    if (now - lastCheck >= 100 || p1Pressed || p2Pressed) {
      lastCheck = now;
      int light = readLightLevel();
      if (light < MIN_LIGHT) {
        if (!blocked) {
          showMessage("light too low", "Need 200 or more");
          Serial.print(F("LIGHT:"));
          Serial.println(light);
        }
        blocked = true;
        showingScore = false;
      } else if (blocked) {
        blocked = false;
        showMenu();
        Serial.print(F("LIGHT:"));
        Serial.println(light);
        continue;
      }
    }

    if (blocked) continue;
    if (p1Pressed || p2Pressed) break;
    if (showingScore && now - start >= 4000) {
      showMenu();
      showingScore = false;
    }
  }

  clapMode = p2Pressed && !p1Pressed;  
  randomSeed(micros());
}

bool startedTooEarly() {
  uint32_t waitTime = random(2000, 5001);
  uint32_t start = millis();

  while (true) {
    readInputs();
    if (clapMode && clapped) return true;
    if (!clapMode && (p1Pressed || p2Pressed)) return true;

    if (now - start >= waitTime && buttonsReleased() && roomIsQuiet()) {
      return false;
    }
  }
}

// Duel: replay the round if both times match or nobody presses.
void playDuelRound() {
  measureButtonTimes();

  if (p1Time == p2Time) {
    if (p1Time == NO_PRESS) Serial.println("NO_RESPONSE");
    else Serial.println("TIE");
    showBothTimes();
    if (p1Time == NO_PRESS) showMessage("No response!", "Replay round");
    else showMessage("Same time!", "Replay round");
    return;
  }

  int winner;
  if (p1Time < p2Time) {
    winner = 1;
    p1Wins++;
  } else {
    winner = 2;
    p2Wins++;
  }

  int winningTime = min(p1Time, p2Time);
  countRound(winningTime);
  sendDuelRound(winner);
  showBothTimes();
  showWinner(winner, winningTime);
}

// Clap: start the timer at GO, even while the beep is playing.
void playClapRound() {

  showMessage("GO!", "Clap now");
  uint32_t go = millis();
  startBuzzer(go);
  startListening(go);

  do {
    readInputs();
    uint32_t reactionTime = now - go;
    if (clapped && reactionTime <= TIME_LIMIT_MS) {
      countRound(reactionTime);
      totalClapTime += reactionTime;
      showClapTime(reactionTime);
      sendClapRound(reactionTime);
      return;
    }
  } while (now - go < TIME_LIMIT_MS);

  showMessage("No clap!", "Replay round");
  Serial.println("NO_RESPONSE");
}

int reactionTime(uint32_t pressedAt, uint32_t go) {
  uint32_t elapsed = pressedAt - go;
  if (elapsed > TIME_LIMIT_MS) return NO_PRESS;
  return elapsed;
}


// LCD messages and results
void showMessage(const char *top, const char *bottom) {
  lcd.clear();
  lcd.print(top);
  lcd.setCursor(0, 1);
  lcd.print(bottom);
}

void showMenu() {
  showMessage("Choose game", "P1 Duel  P2 Clap");
}

void showRoundNumber() {
  lcd.clear();
  lcd.print("Round ");
  lcd.print(roundsPlayed + 1);
  lcd.print('/');
  lcd.print(ROUNDS);
  lcd.setCursor(0, 1);
  if (clapMode) lcd.print("Clap after GO!");
  else lcd.print("Wait for beep...");
}

void showFalseStart() {
  Serial.println("FALSE_START");
  if (clapMode) showMessage("Too early!", "Replay round");
  else showMessage("Too early!", "Release to retry");
}

void printTime(int timeMs) {
  if (timeMs == NO_PRESS) {
    lcd.print("--");
  } else {
    lcd.print(timeMs);
    lcd.print(" ms");
  }
}

void showBothTimes() {
  lcd.clear();
  lcd.print("P1: ");
  printTime(p1Time);
  lcd.setCursor(0, 1);
  lcd.print("P2: ");
  printTime(p2Time);
  waitWithSensors(1200);
}

void showWinner(int winner, int winningTime) {
  lcd.clear();
  lcd.print("Round ");
  lcd.print(roundsPlayed);
  lcd.print(": P");
  lcd.print(winner);
  lcd.print(" wins");
  lcd.setCursor(0, 1);
  printTime(winningTime);
}

void showClapTime(int timeMs) {
  lcd.clear();
  lcd.print("Clap round ");
  lcd.print(roundsPlayed);
  lcd.setCursor(0, 1);
  printTime(timeMs);
}

void showFinalScore() {
  lcd.clear();
  if (clapMode) {
    int average = round((float)totalClapTime / ROUNDS);
    lcd.print("Best: ");
    printTime(bestTime);
    lcd.setCursor(0, 1);
    lcd.print("Avg: ");
    printTime(average);
    sendClapScore(average);
  } else {
    int winner = 1;
    if (p2Wins > p1Wins) winner = 2;
    lcd.print('P');
    lcd.print(winner);
    lcd.print(" wins game ");
    lcd.print(max(p1Wins, p2Wins));
    lcd.print('-');
    lcd.print(min(p1Wins, p2Wins));
    lcd.setCursor(0, 1);
    lcd.print("Best: ");
    printTime(bestTime);
    sendDuelScore(winner);
  }
}

// Wait for the button to settle, but keep the time of the first press.
struct Button {
  int pin;
  bool activeLow;
  bool rawDown;
  bool stableDown;
  uint32_t changedAt;

  bool isDown() {
    if (activeLow) return digitalRead(pin) == LOW;
    return digitalRead(pin) == HIGH;
  }

  void begin(int buttonPin, bool usePullup) {
    pin = buttonPin;
    activeLow = usePullup;
    if (usePullup) pinMode(pin, INPUT_PULLUP);
    else pinMode(pin, INPUT);
    rawDown = isDown();
    stableDown = rawDown;
    changedAt = millis();
  }

  bool newPress() {
    bool down = isDown();
    if (down != rawDown) {
      rawDown = down;
      changedAt = now;
    }
    if (now - changedAt < DEBOUNCE_MS) return false;
    if (rawDown == stableDown) return false;

    stableDown = rawDown;
    return stableDown;
  }
};

Button button1;
Button button2;

struct SoundWindow {
  uint32_t start = 0;
  int lowest = 1023;
  int highest = 0;

  void reset(uint32_t timeMs) {
    start = timeMs;
    lowest = 1023;
    highest = 0;
  }

  int measure(int sound) {
    lowest = min(lowest, sound);
    highest = max(highest, sound);
    return highest - lowest;
  }
};

SoundWindow clapWindow;
SoundWindow roomWindow;
uint32_t lastLoudSound;
uint32_t lastReport;
uint32_t beepStart;
int beepDuration = 250;
bool buzzing = false;
bool ignoreBuzzer = false;

void setupInputs() {
  button1.begin(P1_PIN, P1_ACTIVE_LOW);
  button2.begin(P2_PIN, P2_ACTIVE_LOW);
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);
  lastReport = millis();
  roomWindow.reset(lastReport);
}

void readInputs() {
  static int sound = -1;
  if (sound >= 0) reportSensors(sound);

  now = millis();
  p1Pressed = button1.newPress();
  p2Pressed = button2.newPress();
  updateBuzzer();

  sound = analogRead(SOUND_PIN);
  clapped = clapMode && detectClap(sound);
}

void measureButtonTimes() {
  p1Time = NO_PRESS;
  p2Time = NO_PRESS;
  uint32_t go = millis();
  startBuzzer(go);
  showMessage("GO!", "Press now");

  do {
    readInputs();
    if (p1Pressed && p1Time == NO_PRESS) p1Time = reactionTime(button1.changedAt, go);
    if (p2Pressed && p2Time == NO_PRESS) p2Time = reactionTime(button2.changedAt, go);
    if (p1Time != NO_PRESS && p2Time != NO_PRESS) break;
  } while (now - go < TIME_LIMIT_MS + DEBOUNCE_MS);
}

bool buttonsReleased() {
  return !button1.rawDown && !button1.stableDown &&
         !button2.rawDown && !button2.stableDown;
}

void waitForRelease() {
  while (!buttonsReleased()) {
    readInputs();
  }
}

void waitWithSensors(uint32_t duration) {
  uint32_t start = millis();
  do {
    readInputs();
  } while (now - start < duration);
}

bool roomIsQuiet() {
  return !clapMode || now - lastLoudSound >= 120;
}

void startListening(uint32_t go) {
  clapWindow.reset(go);
}

// Ignore the buzzer and its echo so they don't count as a clap.
bool detectClap(int sound) {
  if (ignoreBuzzer) {
    clapWindow.reset(now);
    return false;
  }

  if (now - clapWindow.start >= 15) clapWindow.reset(now);
  if (clapWindow.measure(sound) < CLAP_THRESHOLD) 
    return false;
  bool newClap = roomIsQuiet();
  lastLoudSound = now;
  return newClap;
}

void startBuzzer(uint32_t go) {
  beepStart = go;
  if (clapMode) {
    beepDuration = 50;
  } else {
    beepDuration = 250;
  }
  if (ACTIVE_BUZZER) digitalWrite(BUZZER_PIN, HIGH);
  else tone(BUZZER_PIN, 2200);
  buzzing = true;
  ignoreBuzzer = true;
}

void updateBuzzer() {
  if (buzzing && now - beepStart >= beepDuration) {
    if (ACTIVE_BUZZER) digitalWrite(BUZZER_PIN, LOW);
    else noTone(BUZZER_PIN);
    buzzing = false;
  }
  if (now - beepStart >= beepDuration + 120) ignoreBuzzer = false;
}

int loudestSound = -1;

// Send light and sound readings to Node-RED every quarter second.
void reportSensors(int sound) {
  if (ignoreBuzzer) {
    roomWindow.reset(now);
  } else {
    const int level = roomWindow.measure(sound);
    if (now - roomWindow.start >= 50) {
      loudestSound = max(loudestSound, level);
      roomWindow.reset(now);
    }
  }

  if (now - lastReport < 250) return;
  if (Serial.availableForWrite() < 30) return;
  lastReport = now;

  const int light = readLightLevel();
  Serial.print(F("LIGHT:"));
  Serial.println(light);
  if (loudestSound >= 0) {
    Serial.print(F("SOUND:"));
    Serial.println(loudestSound);
    loudestSound = -1;
  }
}

// Game events for the Node-RED scoreboard
void sendGameStart() {
  if (!clapMode) {
    Serial.println(F("{\"event\":\"game_start\",\"mode\":\"duel\"}"));
  } else {
    Serial.println(F("{\"event\":\"game_start\",\"mode\":\"clap\"}"));
  }
}

void sendTime(int timeMs) {
  if (timeMs == NO_PRESS) {
    Serial.print(F("null"));
  } else {
    Serial.print(timeMs);
  }
}

void sendDuelRound(int winner) {
  Serial.print(F("{\"event\":\"round\",\"mode\":\"duel\",\"round\":"));
  Serial.print(roundsPlayed);
  Serial.print(F(",\"winner\":\"P"));
  Serial.print(winner);
  Serial.print(F("\",\"p1_ms\":"));
  sendTime(p1Time);
  Serial.print(F(",\"p2_ms\":"));
  sendTime(p2Time);
  Serial.println('}');
}

void sendClapRound(int timeMs) {
  Serial.print(F("{\"event\":\"round\",\"mode\":\"clap\",\"round\":"));
  Serial.print(roundsPlayed);
  Serial.print(F(",\"ms\":"));
  Serial.print(timeMs);
  Serial.println('}');
}

void sendDuelScore(int winner) {
  Serial.print(F("{\"event\":\"game_end\",\"mode\":\"duel\",\"winner\":\"P"));
  Serial.print(winner);
  Serial.print(F("\",\"p1_wins\":"));
  Serial.print(p1Wins);
  Serial.print(F(",\"p2_wins\":"));
  Serial.print(p2Wins);
  Serial.print(F(",\"best_ms\":"));
  Serial.print(bestTime);
  Serial.println('}');
}

void sendClapScore(int averageMs) {
  Serial.print(F("{\"event\":\"game_end\",\"mode\":\"clap\",\"best_ms\":"));
  Serial.print(bestTime);
  Serial.print(F(",\"avg_ms\":"));
  Serial.print(averageMs);
  Serial.println('}');
}
