void runManual() {
  // NEW: Manual tool controls executed
  digitalWrite(PUMP_PIN, rxData.pumpActive ? HIGH : LOW);
  waterServo.write(rxData.nozzleAngle);
  plowServo.write(0);
  
  int joyY_mapped = map(rxData.joyY, 0, 255, -255, 255);
  int joyX_mapped = map(rxData.joyX, 0, 255, -255, 255); 
  
  if (abs(joyY_mapped) < 20) joyY_mapped = 0; 
  if (abs(joyX_mapped) < 20) joyX_mapped = 0; 

  int leftMotorSpeed = constrain(joyY_mapped + joyX_mapped, -255, 255);
  int rightMotorSpeed = constrain(joyY_mapped - joyX_mapped, -255, 255);
  driveMotors(leftMotorSpeed, rightMotorSpeed);

  if (rxData.trigger) dropSeed();
}

void runAutoSeed() {
  digitalWrite(PUMP_PIN, LOW);
  int frontDist = getDistance(TRIG_FRONT, ECHO_FRONT);
  if (frontDist > 45 && frontDist < 150) { 
    stopAll(); plowServo.write(0);
    delay(500); 
    executeStraddleTurn(); 
    return;
  }

  plowServo.write(90); 
  readSideSensors();
  if (leftDist > 25) driveMotors(180, 100);
  else if (rightDist > 25) driveMotors(100, 180);
  else driveMotors(150, 150);

  if (leftTicks >= 20) { 
    stopAll();
    dropSeed(); leftTicks = 0;
  }
}

void runAutoCare() {
  plowServo.write(0); 
  
  // NEW: Even in Autonomous mode, the user can manually control 
  // the water turret and pump using the shift-key logic on the remote!
  digitalWrite(PUMP_PIN, rxData.pumpActive ? HIGH : LOW);
  waterServo.write(rxData.nozzleAngle);

  int frontDist = getDistance(TRIG_FRONT, ECHO_FRONT);
  if (frontDist > 0 && frontDist < 40) { 
    stopAll(); 
    triggerBuzzer(2, 200); 
    delay(1000);           
    executeAisleTurn();    
    return;
  }

  readSideSensors();

  int baseSpeed = 100;  
  int fastWheel = 130;  
  int slowWheel = 75;   

  if (leftDist > 0 && leftDist < 20) driveMotors(fastWheel, slowWheel);
  else if (rightDist > 0 && rightDist < 20) driveMotors(slowWheel, fastWheel); 
  else if (leftDist >= 20 && leftDist <= 35) driveMotors(baseSpeed, baseSpeed);
  else if (rightDist >= 20 && rightDist <= 35) driveMotors(baseSpeed, baseSpeed);
  else if (leftDist > 35 && leftDist < 60) driveMotors(slowWheel, fastWheel); 
  else if (rightDist > 35 && rightDist < 60) driveMotors(fastWheel, slowWheel); 
  else driveMotors(baseSpeed, baseSpeed);
}

void dropSeed() {
  triggerBuzzer(1, 50); 
  seedServo.write(90); 
  delay(200); 
  seedServo.write(0);
}

void executeStraddleTurn() {
  driveByTicks(150, 150, 20); 
  if (isCriticalFailsafeTriggered()) return;

  driveByTicks(-150, 150, 15); 
  if (isCriticalFailsafeTriggered()) return;
  
  driveMotors(120, 120); 
  while (true) {
    receiveRadio();
    updateBuzzer();
    if (isCriticalFailsafeTriggered()) { stopAll(); return; }

    readSideSensors();
    if (leftDist > 0 && leftDist < 20) break; 
    delay(5); 
  }
  stopAll(); delay(200);
  
  driveByTicks(-150, 150, 15); 
  if (isCriticalFailsafeTriggered()) return;

  driveByTicks(150, 150, 15); 
}

void executeAisleTurn() {
  driveByTicks(110, 110, 15);  
  if (isCriticalFailsafeTriggered()) return;
  driveByTicks(110, -110, 15); 
  if (isCriticalFailsafeTriggered()) return;
  
  driveMotors(100, 100); 
  while (true) {
    receiveRadio();
    updateBuzzer();
    if (isCriticalFailsafeTriggered()) { stopAll(); return; }

    readSideSensors();
    if (rightDist > 40) { delay(300); break; } 
    delay(5); 
  }
  stopAll(); delay(200);
  
  driveByTicks(110, -110, 15); 
}