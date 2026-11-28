#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <DHT.h>

// Pin Definitions
#define DHTPIN 2
#define DHTTYPE DHT11     // Change to DHT22 if using DHT22
#define BUTTON_PIN 3
#define TRIG_PIN 4
#define ECHO_PIN 5
#define LDR_PIN A0

// Initialize LCD (0x27 or 0x3F are standard I2C addresses)
LiquidCrystal_I2C lcd(0x27, 16, 2);
DHT dht(DHTPIN, DHTTYPE);

// State & Timing Variables
int displayMode = 0; // 0: Temp, 1: Hum, 2: Light, 3: Dist, 4: Uptime
const int totalModes = 5;

bool lastButtonState = HIGH;
unsigned long lastDebounceTime = 0;
const unsigned long debounceDelay = 50;

unsigned long lastUpdateTime = 0;
const unsigned long updateInterval = 1000; // Read & log every 1 second

// Sensor Data
float temperature = 0.0;
float humidity = 0.0;
int lightPercent = 0;
float distanceCm = 0.0;
unsigned long uptimeSec = 0;

void setup() {
  Serial.begin(9600);
  
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  
  dht.begin();
  lcd.init();
  lcd.backlight();
  
  // Print CSV Header for Python Logger
  Serial.println("Uptime_s,Temperature_C,Humidity_Pct,Light_Pct,Distance_cm");
  
  lcd.setCursor(0, 0);
  lcd.print("Smart Room Mon");
  delay(1000);
  lcd.clear();
}

void loop() {
  unsigned long currentMillis = millis();

  // 1. Handle Pushbutton (with debouncing)
  int reading = digitalRead(BUTTON_PIN);
  if (reading != lastButtonState) {
    lastDebounceTime = currentMillis;
  }
  if ((currentMillis - lastDebounceTime) > debounceDelay) {
    static int buttonState = HIGH;
    if (reading != buttonState) {
      buttonState = reading;
      if (buttonState == LOW) { // Button pressed
        displayMode = (displayMode + 1) % totalModes;
        updateLCD(); // Immediately update display on press
      }
    }
  }
  lastButtonState = reading;

  // 2. Read Sensors, Log to Serial & Refresh LCD every 1 second
  if (currentMillis - lastUpdateTime >= updateInterval) {
    lastUpdateTime = currentMillis;
    
    readSensors();
    logToSerial();
    updateLCD();
  }
}

void readSensors() {
  uptimeSec = millis() / 1000;
  
  // Read DHT
  float t = dht.readTemperature();
  float h = dht.readHumidity();
  if (!isnan(t)) temperature = t;
  if (!isnan(h)) humidity = h;

  // Read LDR (0-1023 mapped to 0-100%)
  int rawLight = analogRead(LDR_PIN);
  lightPercent = map(rawLight, 0, 1023, 0, 100);

  // Read Ultrasonic Distance
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);
  
  long duration = pulseIn(ECHO_PIN, HIGH, 30000); // 30ms timeout (~5m max)
  if (duration == 0) {
    distanceCm = -1; // Out of range
  } else {
    distanceCm = duration * 0.0343 / 2.0;
  }
}

void logToSerial() {
  Serial.print(uptimeSec);
  Serial.print(",");
  Serial.print(temperature, 1);
  Serial.print(",");
  Serial.print(humidity, 1);
  Serial.print(",");
  Serial.print(lightPercent);
  Serial.print(",");
  Serial.println(distanceCm, 1);
}

void updateLCD() {
  lcd.clear();
  lcd.setCursor(0, 0);
  
  switch (displayMode) {
    case 0:
      lcd.print("Temperature:");
      lcd.setCursor(0, 1);
      lcd.print(temperature, 1);
      lcd.print(" C");
      break;
    case 1:
      lcd.print("Humidity:");
      lcd.setCursor(0, 1);
      lcd.print(humidity, 1);
      lcd.print(" %");
      break;
    case 2:
      lcd.print("Light Level:");
      lcd.setCursor(0, 1);
      lcd.print(lightPercent);
      lcd.print(" %");
      break;
    case 3:
      lcd.print("Nearest Object:");
      lcd.setCursor(0, 1);
      if (distanceCm < 0) {
        lcd.print("Out of range");
      } else {
        lcd.print(distanceCm, 1);
        lcd.print(" cm");
      }
      break;
    case 4:
      lcd.print("System Uptime:");
      lcd.setCursor(0, 1);
      lcd.print(uptimeSec);
      lcd.print(" sec");
      break;
  }
}