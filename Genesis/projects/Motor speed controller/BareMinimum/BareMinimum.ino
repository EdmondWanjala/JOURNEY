// USB-Safe Stepper Controller (Wave Drive: 1 coil energized at a time)
// Speed: Potentiometer on A0 | Direction: Pushbutton on D2

const int IN1 = 8;
const int IN2 = 9;
const int IN3 = 10;
const int IN4 = 11;

const int POT_PIN = A0;
const int BTN_PIN = 2;

// Wave-drive sequence (1 coil on per step = lowest current draw)
const int SEQ_LEN = 4;
const uint8_t stepSeq[SEQ_LEN][4] = {
  {1, 0, 0, 0},
  {0, 1, 0, 0},
  {0, 0, 1, 0},
  {0, 0, 0, 1}
};

int seqIndex = 0;
int direction = 1; // 1 = clockwise, -1 = counter-clockwise

// Button debounce variables
int lastBtnReading = HIGH;
int stableBtnState = HIGH;
unsigned long lastDebounceTime = 0;
const unsigned long debounceDelay = 50;

// Step timing limits (microseconds)
unsigned long lastStepMicros = 0;
const unsigned long minStepDelayUs = 2500;  // Fastest reliable wave-drive speed
const unsigned long maxStepDelayUs = 25000; // Slowest speed

void writeCoils(uint8_t a, uint8_t b, uint8_t c, uint8_t d) {
  digitalWrite(IN1, a);
  digitalWrite(IN2, b);
  digitalWrite(IN3, c);
  digitalWrite(IN4, d);
}

void setup() {
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);

  pinMode(POT_PIN, INPUT);
  pinMode(BTN_PIN, INPUT_PULLUP);

  writeCoils(0, 0, 0, 0);
}

void loop() {
  unsigned long nowMs = millis();
  unsigned long nowUs = micros();

  // 1. Check direction button (with debounce)
  int reading = digitalRead(BTN_PIN);
  if (reading != lastBtnReading) {
    lastDebounceTime = nowMs;
  }
  if ((nowMs - lastDebounceTime) > debounceDelay) {
    if (reading != stableBtnState) {
      stableBtnState = reading;
      if (stableBtnState == LOW) {
        direction = -direction; // Reverse direction on button press
      }
    }
  }
  lastBtnReading = reading;

  // 2. Read potentiometer and smooth out jitter
  int potVal = analogRead(POT_PIN); // 0 to 1023
  unsigned long stepIntervalUs = map(
    potVal, 0, 1023, maxStepDelayUs, minStepDelayUs
  );

  // 3. Step motor when timer interval finishes
  if (nowUs - lastStepMicros >= stepIntervalUs) {
    lastStepMicros = nowUs;

    seqIndex += direction;
    if (seqIndex >= SEQ_LEN) seqIndex = 0;
    if (seqIndex < 0) seqIndex = SEQ_LEN - 1;

    writeCoils(
      stepSeq[seqIndex][0],
      stepSeq[seqIndex][1],
      stepSeq[seqIndex][2],
      stepSeq[seqIndex][3]
    );
  }
}
