/*//1: Toggle Button Code & The Mechanics of Interrupts
// External interrupt: button toggles LED instantly
const int ledPin = 13;
const int buttonPin = 2;

// 'volatile' tells the compiler this variable can change unexpectedly outside the main loop
// Changed from false to true so the LED starts ON
volatile bool ledState = true; 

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
}*/
