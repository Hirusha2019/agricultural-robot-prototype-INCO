unsigned long lastDisplayTime = 0;

void initDisplay() {
  if(!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) for(;;); 
  display.clearDisplay();
  display.setTextSize(2);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(10, 20);
  display.print(F("AGRI-BOT"));
  display.display();
  delay(1500);
}

void refreshDisplay() {
  if (millis() - lastDisplayTime < 100) return;
  lastDisplayTime = millis();

  display.clearDisplay();
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.print((millis() - lastAckTime < 500) ? F("TxRx: OK") : F("TxRx: LOST!"));

  display.setCursor(80, 0);
  display.print(F("BAT:"));
  display.print(batteryPercent);
  display.print(F("%"));
  display.drawLine(0, 10, 128, 10, SSD1306_WHITE);

  display.setTextSize(2);
  if (isEstopActive) {
    display.setCursor(15, 25);
    display.print(F("*E-STOP*"));
  } else {
    display.setCursor(10, 25);
    if (currentMode == MODE_MANUAL) display.print(F("MANUAL"));
    else if (currentMode == MODE_SEED) display.print(F("SEEDING"));
    else if (currentMode == MODE_CARE) display.print(F("CARING"));
    
    if (cruiseControlActive) {
      display.setTextSize(1);
      display.setCursor(10, 42);
      display.print(F("CRUISE ON"));
    }
  }

  // LIVE JOYSTICK BOX
  int boxX = 94, boxY = 15, boxS = 30;
  display.drawRect(boxX, boxY, boxS, boxS, SSD1306_WHITE);
  int dotX = boxX + 1 + map(txData.joyX, 0, 255, 0, 26);
  int dotY = boxY + 1 + map(txData.joyY, 0, 255, 0, 26);
  display.fillRect(dotX, dotY, 3, 3, SSD1306_WHITE);

  // BOTTOM STATUS BAR
  display.drawLine(0, 48, 128, 48, SSD1306_WHITE);
  display.setCursor(0, 53);
  display.setTextSize(1); 
  
  if (obstacleDetected) {
    // Highest Priority: Obstacle Warning
    display.print(F("WARN: PATH BLOCKED!"));
  } 
  else if (isShiftHeld || txData.pumpActive) {
    // Show Turret Telemetry ONLY when adjusting OR if the pump is left ON
    display.print(txData.pumpActive ? F("PMP: ON   ") : F("PMP: OFF  "));
    display.print(F("Ang:"));
    display.print(txData.nozzleAngle);
  } 
  else if (txData.trigger) {
    // Show normal trigger status
    display.print(F("Spot Treatment: ON"));
  } 
  else {
    // Default Status
    display.print(F("System OK"));
  }

  display.display();
}