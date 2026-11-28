unsigned long blinkTimer = 0;
bool blinkState = false;

int buzzerBeepsRemaining = 0;
unsigned long buzzerNextChange = 0;
int currentBeepDuration = 100;
bool currentBeepState = false;

void triggerBuzzer(int duration, int beeps) {
  currentBeepDuration = duration;
  buzzerBeepsRemaining = beeps * 2;
  currentBeepState = true;
  buzzerNextChange = millis() + duration;
}

void updateFeedback() {
  unsigned long currentMillis = millis();

  if (currentMillis - blinkTimer >= 50) {
    blinkTimer = currentMillis;
    blinkState = !blinkState;
  }

  bool asyncBuzzerTarget = false;
  if (buzzerBeepsRemaining > 0) {
    if (currentMillis >= buzzerNextChange) {
      buzzerBeepsRemaining--;
      if (buzzerBeepsRemaining > 0) {
        currentBeepState = !currentBeepState;
        buzzerNextChange = currentMillis + (currentBeepState ? currentBeepDuration : 100);
      } else {
        currentBeepState = false;
      }
    }
    asyncBuzzerTarget = currentBeepState;
  }

  if (currentMillis - lastAckTime < 500) {
    digitalWrite(LED_WHITE, HIGH);
  } else {
    digitalWrite(LED_WHITE, blinkState);
  }

  if (isEstopActive) {
    digitalWrite(LED_BLUE, HIGH);
    digitalWrite(LED_GREEN, HIGH);
    digitalWrite(LED_YELLOW, HIGH);
    digitalWrite(BUZZER, asyncBuzzerTarget ? HIGH : LOW);
    return;
  }

  if (obstacleDetected) {
    digitalWrite(LED_BLUE, blinkState);
    digitalWrite(LED_GREEN, blinkState);
    digitalWrite(LED_YELLOW, !blinkState);
    digitalWrite(BUZZER, blinkState ? HIGH : LOW); // Overrides normal beeps for continuous alert
    return;
  }

  digitalWrite(BUZZER, asyncBuzzerTarget ? HIGH : LOW);
  digitalWrite(LED_BLUE, (currentMode == MODE_MANUAL) ? HIGH : LOW);
  
  if (currentMode == MODE_SEED) {
    digitalWrite(LED_GREEN, blinkState);
  } else {
    digitalWrite(LED_GREEN, LOW);
  }

  if (currentMode == MODE_CARE) {
    digitalWrite(LED_YELLOW, blinkState);
  } else {
    digitalWrite(LED_YELLOW, LOW);
  }
}