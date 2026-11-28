#include "config.h"

// Instantiate Objects
RF24 radio(CE_PIN, CSN_PIN);
const byte address[6] = "00001";
Servo seedServo, plowServo, waterServo;

// Globals Initialization
Data_Package rxData;
byte ackPayload = 0; 
unsigned long lastReceiveTime = 0;
int leftDist = 999;
int rightDist = 999;
volatile int leftTicks = 0;
volatile int rightTicks = 0;

void IRAM_ATTR countLeftTick() { leftTicks++; }
void IRAM_ATTR countRightTick() { rightTicks++; }

void setup() {
  Serial.begin(115200);
  initHardware();
  initRadio();
  
  // Default Safe State
  rxData.joyX = 127; rxData.joyY = 127;
  rxData.mode = MODE_MANUAL;
  rxData.eStopActive = false; rxData.trigger = false;
  
  // Two short beeps = Boot Successful
  triggerBuzzer(2, 100);
}

void loop() {
  receiveRadio();
  updateBuzzer(); // Async buzzer processor keeps sounds playing without freezing

  // FAILSAFE 1 & 2: Radio Link & E-Stop
  if (isCriticalFailsafeTriggered()) {
    stopAll();
    return;
  }

  // FAILSAFE 3: Front Obstacle Check
  int frontDist = getDistance(TRIG_FRONT, ECHO_FRONT);
  if (frontDist > 0 && frontDist < 20) { 
    stopAll();
    triggerBuzzer(1, 500); // Async angry beep, DOES NOT FREEZE LOOP!
    ackPayload = 99;       // Alert Remote
    return;
  } else {
    ackPayload = 0; 
  }

  // Execute Current Mode
  if (rxData.mode == MODE_MANUAL) runManual();
  else if (rxData.mode == MODE_SEED) runAutoSeed();
  else if (rxData.mode == MODE_CARE) runAutoCare();
}