const int irSensorPin = 6;                 // IR signal: D6
const int buttonPin = 2;                   // Push button: D2
const int detectionState = LOW;             // IR active LOW
const unsigned long transmitTime = 50UL;   // Send every 50 ms

void setup() {
  pinMode(irSensorPin, INPUT_PULLUP);
  pinMode(buttonPin, INPUT_PULLUP);
  Serial.begin(9600);                       // UART: 9600 baud
}

void loop() {
  bool irDetected = digitalRead(irSensorPin) == detectionState;
  bool buttonPressed = digitalRead(buttonPin) == LOW;

  if (irDetected || buttonPressed) {
    Serial.write('P');                      // Crossing requested
  } else {
    Serial.write('R');                      // Both inputs released
  }

  delay(transmitTime);
}