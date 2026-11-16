//1: Toggle Button Code & The Mechanics of Interrupts
// External interrupt: button toggles LED instantly
const int ledPin = 13;
const int buttonPin = 2;

// 'volatile' tells the compiler this variable can change unexpectedly outside the main loop
volatile bool ledState = false; 

void setup() {
  pinMode(ledPin, OUTPUT);
  // Uses internal resistor to hold pin HIGH until pressed
  pinMode(buttonPin, INPUT_PULLUP); 
  
  // Link Pin 2 to our Interrupt Service Routine (ISR)
  attachInterrupt(digitalPinToInterrupt(buttonPin), buttonISR, FALLING);
}

void loop() {
  digitalWrite(ledPin, ledState);
  
  // Artificial long delay simulating a heavy background workload
  delay(5000); 
}

// ISR: This executes instantly the exact moment pin 2 drops LOW
void buttonISR() {
  ledState = !ledState; 
}
//2. People Counter (Ultrasonic + Dual Interrupts)
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// Pin Definitions
const int TRIG_PIN    = 11;
const int ECHO_PIN    = 2; // Interrupt Pin 0
const int RESET_PIN   = 3; // Interrupt Pin 1

// Target Variables for ISRs (Must be marked volatile)
volatile unsigned long echoStart = 0;
volatile unsigned long echoEnd = 0;
volatile bool echoReceived = false;
volatile int peopleCount = 0;
volatile bool resetFlag = false;

// Setup LCD Address (usually 0x27 or 0x3F for 16x2 displays)
LiquidCrystal_I2C lcd(0x27, 16, 2);

void setup() {
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(RESET_PIN, INPUT_PULLUP); // Keeps Pin 3 HIGH until pressed

  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("People Counter");
  updateLCD();

  // Interrupt 1: Echo pin tracking signal timing alterations
  attachInterrupt(digitalPinToInterrupt(ECHO_PIN), echoISR, CHANGE);
  
  // Interrupt 2: Reset switch to clear calculations instantly
  attachInterrupt(digitalPinToInterrupt(RESET_PIN), resetISR, FALLING);
}

void loop() {
  // Check if the reset interrupt flag was raised
  if (resetFlag) {
    peopleCount = 0;
    resetFlag = false;
    updateLCD();
  }

  // Trigger the ultrasonic sensor pulse
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  // Wait a small moment to let the hardware interrupts register the pulse lengths
  delay(60); 

  if (echoReceived) {
    long duration = echoEnd - echoStart;
    // Calculate distance in cm based on speed of sound
    long distance = duration * 0.034 / 2; 

    // Filter erroneous readings (0 or negative) and check threshold boundary
    if (distance > 0 && distance <= 30) {
      peopleCount++;
      updateLCD();
      
      // Debounce delay block: prevents duplicate counts for the same person crossing
      delay(800); 
    }
    echoReceived = false; 
  }
}

// ISR 1: Measures exact duration of ultrasonic echo bounce back
void echoISR() {
  if (digitalRead(ECHO_PIN) == HIGH) {
    echoStart = micros();
  } else {
    echoEnd = micros();
    echoReceived = true;
  }
}

// ISR 2: Resets the state machine counters
void resetISR() {
  resetFlag = true; 
}

// Helper to push state changes to the display module
void updateLCD() {
  lcd.setCursor(0, 1);
  lcd.print("Count: ");
  lcd.print(peopleCount);
  lcd.print("   "); // Clear trailing numbers
}
