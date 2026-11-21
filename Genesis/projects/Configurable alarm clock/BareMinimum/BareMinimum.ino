#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <EEPROM.h>

// Adjust to 0x3F if your I2C backpack uses that address
#define LCD_ADDR 0x27
LiquidCrystal_I2C lcd(LCD_ADDR, 16, 2);

// Pins
const uint8_t PIN_BTN_MODE = 2;
const uint8_t PIN_BTN_UP   = 3;
const uint8_t PIN_BTN_STOP = 4;
const uint8_t PIN_BUZZER   = 8;

// Active buzzer mode: uses digitalWrite(HIGH/LOW) rather than tone()
const bool PASSIVE_BUZZER = false;

// Active buzzer pulse timing (in milliseconds)
const unsigned long BEEP_ON_MS  = 250;
const unsigned long BEEP_OFF_MS = 250;

// EEPROM addresses & magic byte to detect first-ever boot
const int EEPROM_MAGIC_ADDR   = 0;
const int EEPROM_HOUR_ADDR    = 1;
const int EEPROM_MINUTE_ADDR  = 2;
const int EEPROM_ENABLED_ADDR = 3;
const uint8_t EEPROM_MAGIC    = 0xA5;

// Current clock time (24-hour format)
uint8_t currHour = 12;
uint8_t currMin  = 0;
uint8_t currSec  = 0;

// Alarm settings (persisted in EEPROM)
uint8_t alarmHour    = 6;
uint8_t alarmMin     = 30;
bool    alarmEnabled = true;

// Alarm runtime state
bool alarmRinging     = false;
int  lastTriggeredMin = -1;

// UI Modes: 0 = Clock View, 1 = Set Alarm Hour, 2 = Set Alarm Minute, 3 = Toggle Alarm
uint8_t uiMode = 0;

// millis() timing trackers
unsigned long lastSecondMs = 0;
unsigned long lastBeepMs   = 0;
bool          beepState    = false;
unsigned long lastLcdMs    = 0;

// Debounce helper using millis()
bool buttonPressed(uint8_t pin, uint8_t &lastState, unsigned long &lastChangeMs) {
  const unsigned long debounceDelay = 45;
  uint8_t reading = digitalRead(pin);
  if (reading != lastState) {
    lastChangeMs = millis();
    lastState = reading;
  }
  static bool armed[10] = {true, true, true, true, true, true, true, true, true, true};
  if ((millis() - lastChangeMs) > debounceDelay) {
    if (reading == LOW && armed[pin]) {
      armed[pin] = false;
      return true;
    } else if (reading == HIGH) {
      armed[pin] = true;
    }
  }
  return false;
}

uint8_t lastModeState = HIGH, lastUpState = HIGH, lastStopState = HIGH;
unsigned long lastModeMs = 0, lastUpMs = 0, lastStopMs = 0;

void saveAlarmToEEPROM() {
  EEPROM.update(EEPROM_MAGIC_ADDR, EEPROM_MAGIC);
  EEPROM.update(EEPROM_HOUR_ADDR, alarmHour);
  EEPROM.update(EEPROM_MINUTE_ADDR, alarmMin);
  EEPROM.update(EEPROM_ENABLED_ADDR, alarmEnabled ? 1 : 0);
}

void loadAlarmFromEEPROM() {
  if (EEPROM.read(EEPROM_MAGIC_ADDR) == EEPROM_MAGIC) {
    uint8_t h = EEPROM.read(EEPROM_HOUR_ADDR);
    uint8_t m = EEPROM.read(EEPROM_MINUTE_ADDR);
    uint8_t e = EEPROM.read(EEPROM_ENABLED_ADDR);
    if (h < 24) alarmHour = h;
    if (m < 60) alarmMin = m;
    alarmEnabled = (e != 0);
  } else {
    saveAlarmToEEPROM();
  }
}

void setActiveBuzzer(bool on) {
  beepState = on;
  digitalWrite(PIN_BUZZER, on ? HIGH : LOW);
}

void updateAlarmBuzzer(unsigned long now) {
  if (!alarmRinging) {
    if (beepState) {
      setActiveBuzzer(false);
    }
    return;
  }

  unsigned long interval = beepState ? BEEP_ON_MS : BEEP_OFF_MS;
  if (now - lastBeepMs >= interval) {
    lastBeepMs = now;
    setActiveBuzzer(!beepState);
  }
}

void printTwoDigits(uint8_t val) {
  if (val < 10) lcd.print('0');
  lcd.print(val);
}

void renderDisplay() {
  // Line 1: Current time + Alarm indicator
  lcd.setCursor(0, 0);
  lcd.print("Time ");
  printTwoDigits(currHour);
  lcd.print(':');
  printTwoDigits(currMin);
  lcd.print(':');
  printTwoDigits(currSec);
  lcd.print(alarmEnabled ? " [AL]" : " [--]");

  // Line 2: Mode / Alarm setup or ringing alert
  lcd.setCursor(0, 1);
  if (alarmRinging) {
    lcd.print("ALARM! PRESS BTN");
    return;
  }

  switch (uiMode) {
    case 0:
      lcd.print("Alm ");
      printTwoDigits(alarmHour);
      lcd.print(':');
      printTwoDigits(alarmMin);
      lcd.print("  M:Mode");
      break;
    case 1:
      lcd.print("Set Alm Hr: ");
      printTwoDigits(alarmHour);
      lcd.print(" +");
      break;
    case 2:
      lcd.print("Set Alm Mn: ");
      printTwoDigits(alarmMin);
      lcd.print(" +");
      break;
    case 3:
      lcd.print("Alarm: ");
      lcd.print(alarmEnabled ? "ON " : "OFF");
      lcd.print("  +:Tog");
      break;
  }
}

void setup() {
  pinMode(PIN_BTN_MODE, INPUT_PULLUP);
  pinMode(PIN_BTN_UP, INPUT_PULLUP);
  pinMode(PIN_BTN_STOP, INPUT_PULLUP);
  pinMode(PIN_BUZZER, OUTPUT);
  setActiveBuzzer(false);

  lcd.init();
  lcd.backlight();

  loadAlarmFromEEPROM();

  unsigned long now = millis();
  lastSecondMs = now;
  lastBeepMs   = now;
  lastLcdMs    = now;
}

void loop() {
  unsigned long now = millis();

  // 1. Advance clock every 1000 ms using millis()
  if (now - lastSecondMs >= 1000) {
    lastSecondMs += 1000;
    currSec++;
    if (currSec >= 60) {
      currSec = 0;
      currMin++;
      if (currMin >= 60) {
        currMin = 0;
        currHour = (currHour + 1) % 24;
      }
    }

    // Trigger alarm once per matching minute
    int currentMinuteStamp = currHour * 60 + currMin;
    int alarmMinuteStamp   = alarmHour * 60 + alarmMin;
    if (alarmEnabled && currentMinuteStamp == alarmMinuteStamp && lastTriggeredMin != currentMinuteStamp) {
      alarmRinging = true;
      lastTriggeredMin = currentMinuteStamp;
      lastBeepMs = now;
      setActiveBuzzer(true);
    }
  }

  // 2. Handle buttons
  if (buttonPressed(PIN_BTN_STOP, lastStopState, lastStopMs)) {
    if (alarmRinging) {
      alarmRinging = false;
      setActiveBuzzer(false);
    } else {
      alarmEnabled = !alarmEnabled;
      saveAlarmToEEPROM();
    }
  }

  if (buttonPressed(PIN_BTN_MODE, lastModeState, lastModeMs)) {
    if (alarmRinging) {
      alarmRinging = false;
      setActiveBuzzer(false);
    } else {
      uiMode = (uiMode + 1) % 4;
      if (uiMode == 0) {
        saveAlarmToEEPROM();
      }
    }
  }

  if (buttonPressed(PIN_BTN_UP, lastUpState, lastUpMs)) {
    if (alarmRinging) {
      alarmRinging = false;
      setActiveBuzzer(false);
    } else if (uiMode == 1) {
      alarmHour = (alarmHour + 1) % 24;
    } else if (uiMode == 2) {
      alarmMin = (alarmMin + 1) % 60;
    } else if (uiMode == 3) {
      alarmEnabled = !alarmEnabled;
    }
  }

  // 3. Drive non-blocking active buzzer pulse
  updateAlarmBuzzer(now);

  // 4. Refresh LCD every 150 ms
  if (now - lastLcdMs >= 150) {
    lastLcdMs = now;
    renderDisplay();
  }
}