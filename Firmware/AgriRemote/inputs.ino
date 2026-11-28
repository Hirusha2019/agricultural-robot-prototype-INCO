unsigned long lastEstopTime = 0;
unsigned long lastModeBtnTime = 0;
const int debounceDelay = 50;

static bool lastEstopBtnState = HIGH;
static bool lastManualBtnState = HIGH;
static bool lastSeedBtnState = HIGH;
static bool lastCareBtnState = HIGH;
bool comboProcessed = false;

void readInputs() {
  unsigned long currentMillis = millis();
  
  bool currentTrigger = (digitalRead(JOY_BTN) == LOW);
  bool currentManualBtn = (digitalRead(BTN_BLUE_MANUAL) == LOW);
  bool currentEstopBtn = digitalRead(BTN_RED_STOP);
  bool currentSeedBtn = digitalRead(BTN_GREEN_SEED);
  bool currentCareBtn = digitalRead(BTN_YELLOW_CARE);

  // NEW: Shift Key Logic (Hold the button of your current mode)
  isShiftHeld = false;
  if (currentMode == MODE_MANUAL && currentManualBtn) isShiftHeld = true;
  if (currentMode == MODE_CARE && currentCareBtn == LOW) isShiftHeld = true;
  if (currentMode == MODE_SEED && currentSeedBtn == LOW) isShiftHeld = true;

  if (currentTrigger && currentManualBtn) {
    if (!comboProcessed) {
      cruiseControlActive = !cruiseControlActive;
      triggerBuzzer(150, cruiseControlActive ? 2 : 1);
      comboProcessed = true;
    }
  } else {
    comboProcessed = false;
  }

  // NEW: Turret / Tool Control Logic
  if (isShiftHeld && !isEstopActive) {
    int rawX = analogRead(JOY_X);
    int rawY = 1023 - analogRead(JOY_Y);

    // Aim Nozzle (Maps joystick directly to 0-180 servo degrees)
    txData.nozzleAngle = map(constrain(rawX, 0, 1023), 0, 1023, 0, 180);

    // Push Up to turn Pump ON, Down to turn Pump OFF
    if (rawY > 800 && !txData.pumpActive) {
      txData.pumpActive = true;
      triggerBuzzer(100, 1); // 1 Beep for ON
    } else if (rawY < 200 && txData.pumpActive) {
      txData.pumpActive = false;
      triggerBuzzer(100, 2); // 2 Beeps for OFF
    }

    // Stop robot from steering while you are aiming (unless Cruise Control is driving)
    if (!cruiseControlActive && currentMode == MODE_MANUAL) {
      txData.joyX = 127;
      txData.joyY = 127;
    }
  } 
  // NORMAL DRIVING
  else if (!cruiseControlActive) {
    int rawX = analogRead(JOY_X);
    int rawY = 1023 - analogRead(JOY_Y); 

    if (rawX > 480 && rawX < 540) rawX = 512;
    if (rawY > 480 && rawY < 540) rawY = 512;

    float normX = (rawX - 512) / 512.0;
    float normY = (rawY - 512) / 512.0;
    float expoX = normX * normX * normX;
    float expoY = normY * normY * normY;

    int mapX = 127 + (expoX * 128);
    int mapY = 127 + (expoY * 128);

    txData.joyX = constrain(mapX, 0, 255);
    txData.joyY = constrain(mapY, 0, 255);
  }

  txData.trigger = currentTrigger && !currentManualBtn;

  float vPin = (analogRead(BATT_PIN) * 5.0) / 1023.0;
  float vBatt = vPin * 2.0;
  batteryPercent = map((long)(vBatt * 100), 320, 420, 0, 100);
  batteryPercent = constrain(batteryPercent, 0, 100);

  if (currentEstopBtn == LOW && lastEstopBtnState == HIGH && (currentMillis - lastEstopTime > debounceDelay)) {
    isEstopActive = !isEstopActive;
    txData.eStopActive = isEstopActive;
    
    if (isEstopActive) {
      cruiseControlActive = false;
      txData.joyX = 127;
      txData.joyY = 127;
      txData.pumpActive = false; // Safety shutoff
      triggerBuzzer(1500, 1);
    } else { 
      triggerBuzzer(100, 1);
    }
    lastEstopTime = currentMillis;
  }
  lastEstopBtnState = currentEstopBtn;

  if (!isEstopActive && (currentMillis - lastModeBtnTime > debounceDelay)) {
    if (currentManualBtn && lastManualBtnState == HIGH && !currentTrigger && currentMode != MODE_MANUAL) {
      currentMode = MODE_MANUAL;
      txData.mode = currentMode;
      cruiseControlActive = false;
      triggerBuzzer(100, 1);
      lastModeBtnTime = currentMillis;
    } 
    else if (currentSeedBtn == LOW && lastSeedBtnState == HIGH && currentMode != MODE_SEED) {
      currentMode = MODE_SEED;
      txData.mode = currentMode;
      cruiseControlActive = false;
      triggerBuzzer(100, 2);
      lastModeBtnTime = currentMillis;
    } 
    else if (currentCareBtn == LOW && lastCareBtnState == HIGH && currentMode != MODE_CARE) {
      currentMode = MODE_CARE;
      txData.mode = currentMode;
      cruiseControlActive = false;
      triggerBuzzer(300, 1);
      lastModeBtnTime = currentMillis;
    }
  }
  lastManualBtnState = currentManualBtn;
  lastSeedBtnState = currentSeedBtn;
  lastCareBtnState = currentCareBtn;

  if (currentMillis - lastAckTime > 500 && lastAckTime != 0) {
    cruiseControlActive = false;
    txData.joyX = 127;
    txData.joyY = 127;
    txData.trigger = false;
    txData.pumpActive = false; // Safety shutoff
  }
}