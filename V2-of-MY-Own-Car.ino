const int LEFT_SPEED_PIN = 5;
const int LEFT_FWD_PIN = 2;
const int LEFT_BACK_PIN = 3;
const int RIGHT_FWD_PIN = 4;
const int RIGHT_BACK_PIN = 7;
const int RIGHT_SPEED_PIN = 6;

const int FRONT_TRIG = 8;
const int FRONT_ECHO = 9;
const int LEFT_TRIG = 10;
const int LEFT_ECHO = 11;
const int RIGHT_TRIG = 12;
const int RIGHT_ECHO = 13;
const int BACK_TRIG = A0;
const int BACK_ECHO = A1;

const int CRUISING_SPEED = 175;
const int CAUTIOUS_SPEED = 115;
const int TURNING_SPEED = 165;
const int REVERSE_SPEED = 140;

const int FRONT_DANGER_CM = 26;
const int FRONT_CAUTION_CM = 45;
const int SIDE_SAFE_CM = 24;
const int SIDE_HUG_CM = 15;
const int BACK_DANGER_CM = 22;
const int SIDE_DIFFERENCE_CM = 6;
const int MAX_SENSOR_RANGE_CM = 300;

const unsigned long BRAKE_PAUSE_MS = 120;
const unsigned long SHORT_TURN_MS = 360;
const unsigned long FULL_UTURN_MS = 720;
const unsigned long REVERSE_STEP_MS = 380;
const unsigned long NUDGE_AWAY_MS = 140;
const unsigned long LOOP_BREATHER_MS = 35;

enum TurnMemory {
  NO_MEMORY,
  TURNED_LEFT,
  TURNED_RIGHT
};

TurnMemory lastSafeTurn = NO_MEMORY;
int stuckEscapeCounter = 0;

struct Surroundings {
  int frontCm;
  int leftCm;
  int rightCm;
  int backCm;
};

void setup() {
  Serial.begin(9600);

  pinMode(LEFT_SPEED_PIN, OUTPUT);
  pinMode(LEFT_FWD_PIN, OUTPUT);
  pinMode(LEFT_BACK_PIN, OUTPUT);
  pinMode(RIGHT_FWD_PIN, OUTPUT);
  pinMode(RIGHT_BACK_PIN, OUTPUT);
  pinMode(RIGHT_SPEED_PIN, OUTPUT);

  pinMode(FRONT_TRIG, OUTPUT);
  pinMode(FRONT_ECHO, INPUT);
  pinMode(LEFT_TRIG, OUTPUT);
  pinMode(LEFT_ECHO, INPUT);
  pinMode(RIGHT_TRIG, OUTPUT);
  pinMode(RIGHT_ECHO, INPUT);
  pinMode(BACK_TRIG, OUTPUT);
  pinMode(BACK_ECHO, INPUT);

  comeToAGentleStop();

  Serial.println("boot ok, waiting a bit");

  delay(1200);
}

void loop() {
  Surroundings view = scanAllFourDirections();
  shareWhatISee(view);

  bool frontBlocked = (view.frontCm <= FRONT_DANGER_CM);

  if (!frontBlocked) {
    stuckEscapeCounter = 0;
    driveForwardSmartly(view);
  } else {
    Serial.println("blocked ahead, stopping");
    comeToAGentleStop();
    delay(BRAKE_PAUSE_MS);

    Surroundings freshView = scanAllFourDirections();
    shareWhatISee(freshView);
    chooseOpenDirectionAndEscape(freshView);
  }

  delay(LOOP_BREATHER_MS);
}

void driveForwardSmartly(Surroundings view) {
  bool leftTooClose = (view.leftCm < SIDE_HUG_CM);
  bool rightTooClose = (view.rightCm < SIDE_HUG_CM);

  if (leftTooClose && !rightTooClose && view.rightCm >= SIDE_SAFE_CM) {
    Serial.println("too close left, nudge right");
    pivotRight(CAUTIOUS_SPEED);
    lastSafeTurn = TURNED_RIGHT;
    delay(NUDGE_AWAY_MS);
    return;
  }

  if (rightTooClose && !leftTooClose && view.leftCm >= SIDE_SAFE_CM) {
    Serial.println("too close right, nudge left");
    pivotLeft(CAUTIOUS_SPEED);
    lastSafeTurn = TURNED_LEFT;
    delay(NUDGE_AWAY_MS);
    return;
  }

  if (view.frontCm <= FRONT_CAUTION_CM) {
    Serial.println("slowing down");
    moveForward(CAUTIOUS_SPEED, CAUTIOUS_SPEED);
  } else {
    Serial.println("clear, fwd");
    moveForward(CRUISING_SPEED, CRUISING_SPEED);
  }
}

void chooseOpenDirectionAndEscape(Surroundings view) {
  bool leftIsOpen = (view.leftCm >= SIDE_SAFE_CM);
  bool rightIsOpen = (view.rightCm >= SIDE_SAFE_CM);
  bool backIsOpen = (view.backCm >= BACK_DANGER_CM);

  if (leftIsOpen && rightIsOpen) {
    int gapDifference = view.leftCm - view.rightCm;

    if (gapDifference > SIDE_DIFFERENCE_CM) {
      Serial.println("both open, more room left");
      turnAwaySafelyToLeft();
    } else if (gapDifference < -SIDE_DIFFERENCE_CM) {
      Serial.println("both open, more room right");
      turnAwaySafelyToRight();
    } else {
      if (lastSafeTurn == TURNED_RIGHT) {
        Serial.println("tie, going right again");
        turnAwaySafelyToRight();
      } else {
        Serial.println("tie, going left");
        turnAwaySafelyToLeft();
      }
    }
    return;
  }

  if (leftIsOpen && !rightIsOpen) {
    Serial.println("right blocked, turning left");
    turnAwaySafelyToLeft();
    return;
  }

  if (rightIsOpen && !leftIsOpen) {
    Serial.println("left blocked, turning right");
    turnAwaySafelyToRight();
    return;
  }

  stuckEscapeCounter++;
  Serial.println("stuck in front, checking back");

  if (backIsOpen) {
    Serial.println("backing up");
    moveBackward(REVERSE_SPEED);
    delay(REVERSE_STEP_MS);
    comeToAGentleStop();
    delay(BRAKE_PAUSE_MS);

    Surroundings afterReverse = scanAllFourDirections();
    shareWhatISee(afterReverse);

    if (afterReverse.leftCm >= afterReverse.rightCm && afterReverse.leftCm >= SIDE_SAFE_CM) {
      Serial.println("left opened up, turning left");
      turnAwaySafelyToLeft();
    } else if (afterReverse.rightCm >= SIDE_SAFE_CM) {
      Serial.println("right opened up, turning right");
      turnAwaySafelyToRight();
    } else {
      Serial.println("still tight, doing u-turn");
      performSmartUTurn(afterReverse);
    }
  } else {
    Serial.println("boxed in all sides, waiting");
    comeToAGentleStop();
    delay(500);
  }
}

void turnAwaySafelyToLeft() {
  pivotLeft(TURNING_SPEED);
  delay(SHORT_TURN_MS);
  comeToAGentleStop();
  lastSafeTurn = TURNED_LEFT;
  delay(70);
}

void turnAwaySafelyToRight() {
  pivotRight(TURNING_SPEED);
  delay(SHORT_TURN_MS);
  comeToAGentleStop();
  lastSafeTurn = TURNED_RIGHT;
  delay(70);
}

void performSmartUTurn(Surroundings view) {
  if (view.leftCm >= view.rightCm) {
    pivotLeft(TURNING_SPEED);
    lastSafeTurn = TURNED_LEFT;
  } else {
    pivotRight(TURNING_SPEED);
    lastSafeTurn = TURNED_RIGHT;
  }
  delay(FULL_UTURN_MS);
  comeToAGentleStop();
  delay(90);
}

Surroundings scanAllFourDirections() {
  Surroundings reading;
  reading.frontCm = measureSteadyDistanceCm(FRONT_TRIG, FRONT_ECHO);
  delay(12);
  reading.leftCm = measureSteadyDistanceCm(LEFT_TRIG, LEFT_ECHO);
  delay(12);
  reading.rightCm = measureSteadyDistanceCm(RIGHT_TRIG, RIGHT_ECHO);
  delay(12);
  reading.backCm = measureSteadyDistanceCm(BACK_TRIG, BACK_ECHO);
  return reading;
}

int measureSteadyDistanceCm(int trigPin, int echoPin) {
  int first = readSingleUltrasonicCm(trigPin, echoPin);
  delay(6);
  int second = readSingleUltrasonicCm(trigPin, echoPin);
  delay(6);
  int third = readSingleUltrasonicCm(trigPin, echoPin);

  if (first > second) { int temp = first; first = second; second = temp; }
  if (second > third) { int temp = second; second = third; third = temp; }
  if (first > second) { int temp = first; first = second; second = temp; }

  return second;
}

int readSingleUltrasonicCm(int trigPin, int echoPin) {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(3);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  unsigned long echoTimeUs = pulseIn(echoPin, HIGH, 20000UL);
  if (echoTimeUs == 0) {
    return MAX_SENSOR_RANGE_CM;
  }

  int distanceCm = (int)(echoTimeUs * 0.0343 / 2.0);
  if (distanceCm <= 0 || distanceCm > MAX_SENSOR_RANGE_CM) {
    return MAX_SENSOR_RANGE_CM;
  }
  return distanceCm;
}

void moveForward(int leftSpeed, int rightSpeed) {
  digitalWrite(LEFT_FWD_PIN, HIGH);
  digitalWrite(LEFT_BACK_PIN, LOW);
  digitalWrite(RIGHT_FWD_PIN, HIGH);
  digitalWrite(RIGHT_BACK_PIN, LOW);
  analogWrite(LEFT_SPEED_PIN, constrain(leftSpeed, 0, 255));
  analogWrite(RIGHT_SPEED_PIN, constrain(rightSpeed, 0, 255));
}

void moveBackward(int speedValue) {
  int safeSpeed = constrain(speedValue, 0, 255);
  digitalWrite(LEFT_FWD_PIN, LOW);
  digitalWrite(LEFT_BACK_PIN, HIGH);
  digitalWrite(RIGHT_FWD_PIN, LOW);
  digitalWrite(RIGHT_BACK_PIN, HIGH);
  analogWrite(LEFT_SPEED_PIN, safeSpeed);
  analogWrite(RIGHT_SPEED_PIN, safeSpeed);
}

void pivotLeft(int speedValue) {
  int safeSpeed = constrain(speedValue, 0, 255);
  digitalWrite(LEFT_FWD_PIN, LOW);
  digitalWrite(LEFT_BACK_PIN, HIGH);
  digitalWrite(RIGHT_FWD_PIN, HIGH);
  digitalWrite(RIGHT_BACK_PIN, LOW);
  analogWrite(LEFT_SPEED_PIN, safeSpeed);
  analogWrite(RIGHT_SPEED_PIN, safeSpeed);
}

void pivotRight(int speedValue) {
  int safeSpeed = constrain(speedValue, 0, 255);
  digitalWrite(LEFT_FWD_PIN, HIGH);
  digitalWrite(LEFT_BACK_PIN, LOW);
  digitalWrite(RIGHT_FWD_PIN, LOW);
  digitalWrite(RIGHT_BACK_PIN, HIGH);
  analogWrite(LEFT_SPEED_PIN, safeSpeed);
  analogWrite(RIGHT_SPEED_PIN, safeSpeed);
}

void comeToAGentleStop() {
  digitalWrite(LEFT_FWD_PIN, LOW);
  digitalWrite(LEFT_BACK_PIN, LOW);
  digitalWrite(RIGHT_FWD_PIN, LOW);
  digitalWrite(RIGHT_BACK_PIN, LOW);
  analogWrite(LEFT_SPEED_PIN, 0);
  analogWrite(RIGHT_SPEED_PIN, 0);
}

void shareWhatISee(Surroundings view) {
  Serial.print("F:");
  Serial.print(view.frontCm);
  Serial.print(" L:");
  Serial.print(view.leftCm);
  Serial.print(" R:");
  Serial.print(view.rightCm);
  Serial.print(" B:");
  Serial.println(view.backCm);
}
