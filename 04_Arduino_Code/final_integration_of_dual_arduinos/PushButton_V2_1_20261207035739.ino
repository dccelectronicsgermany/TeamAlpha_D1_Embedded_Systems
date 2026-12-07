const int buttonPin = 2;           // Push button: D2
const long baudRate = 9600;       // UART communication
const int transmitTime = 100;     // Transmission every 100 ms

void setup() {
  pinMode(buttonPin, INPUT_PULLUP);
  Serial.begin(baudRate);
}

void loop() {
  if (digitalRead(buttonPin) == LOW) {

    Serial.write('P');             // Button PRESSED

  } else {

    Serial.write('R');             // Button RELEASED

  }

  delay(transmitTime);
}