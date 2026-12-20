enum State { RED, GREEN, YELLOW, PED_WAIT, PED_GREEN, PED_END };

class TrafficLight {
private:
  const int carRedPin = 13;                  // Traffic RED
  const int carYellowPin = 12;               // Traffic YELLOW
  const int carGreenPin = 11;                // Traffic GREEN
  const int pedRedPin = 10;                  // Pedestrian RED
  const int pedGreenPin = 9;                  // Pedestrian GREEN
  const int trigPin = 5;                     // Ultrasonic TRIG
  const int echoPin = 6;                     // Ultrasonic ECHO

  const float safeDistance = 50.0f;          // cm
  const unsigned long t20 = 2000UL;          // Traffic RED/GREEN: 2 s
  const unsigned long t5 = 2000UL;           // Traffic YELLOW: 2 s
  const unsigned long pedestrianTime = 2000UL; // After release: 2 s
  const unsigned long transitionTime = 1000UL; // Both RED: 1 s
  const unsigned long measureInterval = 100UL; // Measure every 100 ms

  State state = RED;
  unsigned long lastChange = 0;
  unsigned long lastMeasure = 0;
  unsigned long releaseTime = 0;
  bool pedestrianDetected = false;
  bool requestPending = false;
  bool releaseTimerActive = false;
  bool distanceClear = false;

  void changeState(State next) {
    state = next;
    lastChange = millis();

    digitalWrite(carGreenPin, LOW);
    digitalWrite(carYellowPin, LOW);
    digitalWrite(pedGreenPin, LOW);
    digitalWrite(carRedPin, HIGH);
    digitalWrite(pedRedPin, HIGH);

    if (state == GREEN) {
      digitalWrite(carRedPin, LOW);
      digitalWrite(carGreenPin, HIGH);
    } else if (state == YELLOW) {
      digitalWrite(carRedPin, LOW);
      digitalWrite(carYellowPin, HIGH);
    } else if (state == PED_GREEN) {
      digitalWrite(pedRedPin, LOW);
      digitalWrite(pedGreenPin, HIGH);
      releaseTimerActive = false;
    }
  }

  void readUART() {
    while (Serial.available() > 0) {
      char command = Serial.read();
      if (command == 'P') {
        pedestrianDetected = true;
        requestPending = true;
      } else if (command == 'R') {
        pedestrianDetected = false;
      }
    }
  }

  void measureDistance() {
    if (millis() - lastMeasure < measureInterval) return;
    lastMeasure = millis();

    digitalWrite(trigPin, LOW);
    delayMicroseconds(2);
    digitalWrite(trigPin, HIGH);
    delayMicroseconds(10);
    digitalWrite(trigPin, LOW);

    unsigned long duration = pulseIn(echoPin, HIGH, 30000UL);
    float distance = duration * 0.0343f / 2.0f;
    bool valid = duration > 0 && distance >= 2.0f
                 && distance <= 400.0f;
    distanceClear = valid && distance > safeDistance;

    if (!valid) {
      Serial.println("Invalid distance | Vehicle BLOCKED");
    } else {
      Serial.print("Distance: ");
      Serial.print(distance, 1);
      Serial.print(" cm | Vehicle ");
      Serial.println(distanceClear ? "FREE" : "BLOCKED");
    }
  }

public:
  void begin() {
    pinMode(carRedPin, OUTPUT);
    pinMode(carYellowPin, OUTPUT);
    pinMode(carGreenPin, OUTPUT);
    pinMode(pedRedPin, OUTPUT);
    pinMode(pedGreenPin, OUTPUT);
    pinMode(trigPin, OUTPUT);
    pinMode(echoPin, INPUT);
    digitalWrite(trigPin, LOW);
    Serial.begin(9600);
    changeState(RED);
  }

  void update() {
    readUART();
    measureDistance();
    unsigned long now = millis();
    unsigned long elapsed = now - lastChange;

    // Pedestrian requests override normal vehicle traffic.
    if (requestPending && (state == RED || state == GREEN ||
                           state == YELLOW || state == PED_END)) {
      changeState(PED_WAIT);
      return;
    }

    // Ultrasonic sensor controls vehicle traffic only.
    if (!distanceClear &&
        (state == RED || state == GREEN || state == YELLOW)) {
      if (state != RED) changeState(RED);
      lastChange = now;                     // Hold RED while blocked
      return;
    }

    switch (state) {
      case RED:
        if (elapsed >= t20) changeState(GREEN);
        break;

      case GREEN:
        if (elapsed >= t20) changeState(YELLOW);
        break;

      case YELLOW:
        if (elapsed >= t5) changeState(RED);
        break;

      case PED_WAIT:
        // Both RED first; distance does not gate pedestrian GREEN.
        if (elapsed >= transitionTime) changeState(PED_GREEN);
        break;

      case PED_GREEN:
        // Keep crossing active while either request input is held.
        if (pedestrianDetected) {
          releaseTimerActive = false;
        } else {
          if (!releaseTimerActive) {
            releaseTime = now;
            releaseTimerActive = true;
          }
          if (now - releaseTime >= pedestrianTime) {
            requestPending = false;
            changeState(PED_END);
          }
        }
        break;

      case PED_END:
        // Both RED before resuming; obey ultrasonic vehicle stop.
        if (elapsed >= transitionTime) {
          changeState(distanceClear ? GREEN : RED);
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