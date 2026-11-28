#include "config.h"

RF24 radio(CE_PIN, CSN_PIN);
const byte address[6] = "00001";
Adafruit_SSD1306 display(128, 64, &Wire, -1);

Data_Package txData;
int currentMode = MODE_MANUAL;
bool isEstopActive = false;
bool obstacleDetected = false;
bool cruiseControlActive = false; 
bool isShiftHeld = false; // NEW: Tracks if Turret mode is active
int batteryPercent = 100;
unsigned long lastAckTime = 0;

void initPins() {
  pinMode(JOY_BTN, INPUT_PULLUP);
  pinMode(BTN_BLUE_MANUAL, INPUT_PULLUP);
  pinMode(BTN_GREEN_SEED, INPUT_PULLUP);
  pinMode(BTN_YELLOW_CARE, INPUT_PULLUP);
  pinMode(BTN_RED_STOP, INPUT_PULLUP);

  pinMode(LED_YELLOW, OUTPUT);
  pinMode(LED_GREEN, OUTPUT);
  pinMode(LED_BLUE, OUTPUT);
  pinMode(LED_WHITE, OUTPUT);
  pinMode(BUZZER, OUTPUT);
}

void setup() {
  Serial.begin(115200);

  initDisplay();
  Wire.setClock(400000); 
  
  initPins();
  initRadio();

  digitalWrite(BUZZER, HIGH); delay(200);
  digitalWrite(BUZZER, LOW);  delay(100);
  digitalWrite(BUZZER, HIGH); delay(200);
  digitalWrite(BUZZER, LOW);

  txData.joyX = 127;
  txData.joyY = 127;
  txData.mode = MODE_MANUAL;
  txData.trigger = false;
  txData.eStopActive = false;
  
  // NEW: Default Water States
  txData.pumpActive = false; 
  txData.nozzleAngle = 90; 
}

void loop() {
  readInputs();
  updateFeedback();
  sendRadio();
  refreshDisplay();
}