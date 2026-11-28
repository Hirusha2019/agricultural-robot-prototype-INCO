#ifndef CONFIG_H
#define CONFIG_H

#include <SPI.h>
#include <RF24.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define CE_PIN 9
#define CSN_PIN 10
#define JOY_X A7
#define JOY_Y A6
#define JOY_BTN 3
#define BTN_BLUE_MANUAL 5    
#define BTN_GREEN_SEED A3  
#define BTN_YELLOW_CARE A1 
#define BTN_RED_STOP A2    
#define LED_YELLOW 2
#define LED_GREEN 6
#define LED_BLUE 7
#define LED_WHITE 8
#define BUZZER 4
#define BATT_PIN A0

#define MODE_MANUAL 0
#define MODE_SEED 1
#define MODE_CARE 2

struct __attribute__((packed)) Data_Package {
  byte joyX;        
  byte joyY;        
  byte mode;        
  bool trigger;     
  bool eStopActive; 
  bool pumpActive;    // NEW: Manual Pump control
  byte nozzleAngle;   // NEW: Manual Servo Angle control (0-180)
};

extern Data_Package txData;
extern int currentMode;
extern bool isEstopActive;
extern bool obstacleDetected;
extern bool cruiseControlActive; 
extern bool isShiftHeld;
extern int batteryPercent;
extern unsigned long lastAckTime;

void triggerBuzzer(int duration, int beeps = 1);

#endif