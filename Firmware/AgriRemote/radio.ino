unsigned long lastTransmitTime = 0;
const int transmitInterval = 30;

void initRadio() {
  if (!radio.begin()) {
    display.clearDisplay();
    display.setCursor(0,20);
    display.print(F("RADIO ERROR!"));
    display.display();
    while (1) {}
  }
  
  radio.openWritingPipe(address);
  
  // FIX 1: Lower power for desk/indoor testing (Prevents Saturation)
  // When you go outside to the farm, change this back to RF24_PA_MAX
  radio.setPALevel(RF24_PA_LOW); 
  
  radio.setDataRate(RF24_250KBPS);
  
  // FIX 2: Move communication out of the crowded home Wi-Fi frequency
  radio.setChannel(108); 
  
  // FIX 3: Auto-Retry (Wait 1500us between retries, try up to 15 times)
  radio.setRetries(5, 15); 
  
  radio.enableDynamicPayloads();
  radio.enableAckPayload();
  radio.stopListening();
}

void sendRadio() {
  if (millis() - lastTransmitTime >= transmitInterval) {
    lastTransmitTime = millis();
    if (radio.write(&txData, sizeof(Data_Package))) {
      lastAckTime = millis();
      if (radio.isAckPayloadAvailable()) { 
        byte robotStatus;
        radio.read(&robotStatus, sizeof(robotStatus));
        obstacleDetected = (robotStatus == 99);
      }
    }
  }
}