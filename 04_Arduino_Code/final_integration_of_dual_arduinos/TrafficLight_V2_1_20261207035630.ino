enum State {
  RED,
  GREEN,
  YELLOW,
  PED_WAIT,
  PED_GREEN,
  PED_END
};

class TrafficLight {
private:

  // Traffic light pins
  const int carRedPin = 4;                     // Traffic RED
  const int carYellowPin = 7;                  // Traffic YELLOW
  const int carGreenPin = 8;                   // Traffic GREEN

  // Pedestrian light pins
  const int pedRedPin = 12;                    // Pedestrian RED
  const int pedGreenPin = 13;                  // Pedestrian GREEN

  // Timing parameters
  const unsigned long t20 = 2000UL;           // RED and GREEN: 2 s
  const unsigned long t5 = 500UL;              // YELLOW: 0.5 s
  const unsigned long pedestrianTime = 5000UL; // Pedestrian GREEN: 5 s
  const unsigned long transitionTime = 1000UL; // Both RED: 1 s

  // UART communication
  const unsigned long baudRate = 9600UL;      // 9600 baud

  unsigned long lastChange = 0;
  unsigned long releaseTime = 0;

  bool buttonPressed = false;
  bool releaseTimerActive = false;

  State state = RED;

  void changeState(State newState) {

    state = newState;
    lastChange = millis();

    // Switch OFF green and yellow LEDs
    digitalWrite(carGreenPin, LOW);
    digitalWrite(carYellowPin, LOW);
    digitalWrite(pedGreenPin, LOW);

    // Default condition: both RED
    digitalWrite(carRedPin, HIGH);
    digitalWrite(pedRedPin, HIGH);

    switch (state) {

      case RED:                              // Both RED
        break;

      case GREEN:                            // Traffic GREEN
        digitalWrite(carRedPin, LOW);
        digitalWrite(carGreenPin, HIGH);
        break;

      case YELLOW:                           // Traffic YELLOW
        digitalWrite(carRedPin, LOW);
        digitalWrite(carYellowPin, HIGH);
        break;

      case PED_WAIT:                         // Both RED: 1 s
        break;

      case PED_GREEN:                        // Pedestrian GREEN
        digitalWrite(pedRedPin, LOW);
        digitalWrite(pedGreenPin, HIGH);

        releaseTimerActive = false;
        break;

      case PED_END:                          // Both RED: 1 s
        break;
    }
  }

  // Receive UART data from Arduino 2
  void readUART() {

    while (Serial.available() > 0) {

      char received = Serial.read();

      if (received == 'P') {

        buttonPressed = true;                // Button pressed

      } else if (received == 'R') {

        buttonPressed = false;               // Button released
      }
    }
  }

public:

  void begin() {

    pinMode(carRedPin, OUTPUT);               // D4
    pinMode(carYellowPin, OUTPUT);            // D7
    pinMode(carGreenPin, OUTPUT);             // D8

    pinMode(pedRedPin, OUTPUT);               // D12
    pinMode(pedGreenPin, OUTPUT);             // D13

    Serial.begin(baudRate);                  // Initialize UART

    changeState(RED);                        // Start with both RED
  }

  void update() {

    readUART();

    unsigned long currentTime = millis();
    unsigned long elapsed = currentTime - lastChange;

    // Interrupt traffic when button is pressed
    if (buttonPressed &&
        (state == RED ||
         state == GREEN ||
         state == YELLOW ||
         state == PED_END)) {

      changeState(PED_WAIT);
      return;
    }

    switch (state) {

      case RED:

        if (elapsed >= t20) {                // RED: 2 seconds

          changeState(GREEN);
        }

        break;

      case GREEN:

        if (elapsed >= t20) {                // GREEN: 2 seconds

          changeState(YELLOW);
        }

        break;

      case YELLOW:

        if (elapsed >= t5) {                 // YELLOW: 0.5 seconds

          changeState(RED);
        }

        break;

      case PED_WAIT:

        if (elapsed >= transitionTime) {    // Both RED: 1 second

          changeState(PED_GREEN);
        }

        break;

      case PED_GREEN:

        if (buttonPressed) {

          // Keep pedestrian GREEN while button is held
          releaseTimerActive = false;

        } else {

          // Start countdown after button release
          if (!releaseTimerActive) {

            releaseTime = currentTime;
            releaseTimerActive = true;
          }

          // Pedestrian GREEN remains ON for 5 seconds
          if (currentTime - releaseTime >= pedestrianTime) {

            changeState(PED_END);
          }
        }

        break;

      case PED_END:

        if (elapsed >= transitionTime) {    // Both RED: 1 second

          changeState(GREEN);
        }

        break;
    }
  }
};

TrafficLight trafficLight;

void setup() {

  trafficLight.begin();

}

void loop() {

  trafficLight.update();

}
