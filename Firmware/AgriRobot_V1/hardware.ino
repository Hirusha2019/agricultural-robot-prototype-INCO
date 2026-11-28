// Async Buzzer Variables
int buzzerBeepsRemaining = 0;
unsigned long buzzerNextChange = 0;
bool buzzerState = false;
int currentBuzzerDuration = 100;

void initHardware() {
  pinMode(ENA, OUTPUT); pinMode(IN1, OUTPUT); pinMode(IN2, OUTPUT);
  pinMode(ENB, OUTPUT); pinMode(IN3, OUTPUT); pinMode(IN4, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(PUMP_PIN, OUTPUT);
  digitalWrite(PUMP_PIN, LOW);
  
  pinMode(TRIG_FRONT, OUTPUT); pinMode(ECHO_FRONT, INPUT);
  pinMode(TRIG_SIDES, OUTPUT); pinMode(ECHO_LEFT, INPUT);
  pinMode(ECHO_RIGHT, INPUT);
  
  pinMode(HALL_LEFT, INPUT_PULLUP);
  pinMode(HALL_RIGHT, INPUT); 
  attachInterrupt(digitalPinToInterrupt(HALL_LEFT), countLeftTick, RISING);
  attachInterrupt(digitalPinToInterrupt(HALL_RIGHT), countRightTick, RISING);

  seedServo.setPeriodHertz(50); seedServo.attach(SERVO_SEED, 500, 2400); seedServo.write(0);
  plowServo.setPeriodHertz(50); plowServo.attach(SERVO_PLOW, 500, 2400); plowServo.write(0);
  waterServo.setPeriodHertz(50); waterServo.attach(SERVO_WATER, 500, 2400); waterServo.write(0);
}

void initRadio() {
  radio.begin(); 
  radio.openReadingPipe(0, address);
  
  // FIX 1: Match the remote's power level
  radio.setPALevel(RF24_PA_LOW); 
  
  radio.setDataRate(RF24_250KBPS);
  
  // FIX 2: Must perfectly match the remote's new channel
  radio.setChannel(108); 
  
  radio.enableDynamicPayloads(); 
  radio.enableAckPayload();
  radio.writeAckPayload(0, &ackPayload, sizeof(ackPayload));
  radio.startListening();
}

void receiveRadio() {
  if (radio.available()) {
    radio.read(&rxData, sizeof(Data_Package));
    lastReceiveTime = millis();
    radio.writeAckPayload(0, &ackPayload, sizeof(ackPayload));
  }
}

// ----------------- NON-BLOCKING BUZZER -----------------
void triggerBuzzer(int times, int duration) {
  if (buzzerBeepsRemaining > 0) return; // Don't interrupt current sequence
  buzzerBeepsRemaining = times * 2;
  currentBuzzerDuration = duration;
  buzzerState = true;
  digitalWrite(BUZZER_PIN, HIGH);
  buzzerNextChange = millis() + duration;
}

void updateBuzzer() {
  if (buzzerBeepsRemaining > 0 && millis() >= buzzerNextChange) {
    buzzerBeepsRemaining--;
    if (buzzerBeepsRemaining > 0) {
      buzzerState = !buzzerState;
      digitalWrite(BUZZER_PIN, buzzerState ? HIGH : LOW);
      buzzerNextChange = millis() + (buzzerState ? currentBuzzerDuration : 100);
    } else {
      buzzerState = false;
      digitalWrite(BUZZER_PIN, LOW);
    }
  }
}

bool isCriticalFailsafeTriggered() {
  // Returns true if radio connection is lost OR remote E-Stop is active
  return (millis() - lastReceiveTime > 1000) || rxData.eStopActive;
}

int getDistance(int trigPin, int echoPin) {
  digitalWrite(trigPin, LOW); delayMicroseconds(2);
  digitalWrite(trigPin, HIGH); delayMicroseconds(10);
  digitalWrite(trigPin, LOW);
  
  // BUG FIX: Reduced timeout from 25000 to 10000. 
  // Prevents the main loop from freezing if sensors face an open field.
  // 10000us limits detection to ~1.7 meters which is plenty for this robot.
  long duration = pulseIn(echoPin, HIGH, 10000); 
  
  if (duration == 0) return 999;
  return duration * 0.034 / 2;
}

void readSideSensors() {
  leftDist = getDistance(TRIG_SIDES, ECHO_LEFT);
  delay(30); // Allow physical sound waves to dissipate 
  rightDist = getDistance(TRIG_SIDES, ECHO_RIGHT);
}

void stopAll() {
  digitalWrite(IN1, LOW); digitalWrite(IN2, LOW); analogWrite(ENA, 0);
  digitalWrite(IN3, LOW); digitalWrite(IN4, LOW); analogWrite(ENB, 0);
}

void driveMotors(int leftSpeed, int rightSpeed) {
  if (leftSpeed > 0) { digitalWrite(IN1, HIGH); digitalWrite(IN2, LOW); } 
  else if (leftSpeed < 0) { digitalWrite(IN1, LOW); digitalWrite(IN2, HIGH); } 
  else { digitalWrite(IN1, LOW); digitalWrite(IN2, LOW); }
  
  if (rightSpeed > 0) { digitalWrite(IN3, HIGH); digitalWrite(IN4, LOW); } 
  else if (rightSpeed < 0) { digitalWrite(IN3, LOW); digitalWrite(IN4, HIGH); } 
  else { digitalWrite(IN3, LOW); digitalWrite(IN4, LOW); }

  analogWrite(ENA, abs(leftSpeed)); analogWrite(ENB, abs(rightSpeed));
}

void driveByTicks(int leftSpeed, int rightSpeed, int targetTicks) {
  leftTicks = 0;
  rightTicks = 0; // Reset right ticks too to keep data clean
  driveMotors(leftSpeed, rightSpeed);
  
  // BUG FIX: Timeout logic
  unsigned long startMoveTime = millis();
  unsigned long timeout = targetTicks * 150; // Allow 150ms per tick maximum
  
  while (leftTicks < targetTicks) {
    receiveRadio(); 
    updateBuzzer();
    
    if (isCriticalFailsafeTriggered()) { 
      stopAll(); 
      return; 
    }
    
    // Break out if wheels are physically stuck in mud/plants
    if (millis() - startMoveTime > timeout) {
      stopAll();
      triggerBuzzer(3, 100); // 3 rapid beeps indicate a stuck wheel error
      break; 
    }
    
    delay(1); // Feed the ESP32 Watchdog
  }
  stopAll();
  delay(200);
}