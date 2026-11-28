#ifndef CONFIG_H
#define CONFIG_H

#include <SPI.h>
#include <RF24.h>
#include <ESP32Servo.h>

#define CE_PIN 22
#define CSN_PIN 21
#define ENA 32
#define IN1 33
#define IN2 25
#define ENB 14
#define IN3 27  
#define IN4 26  
#define HALL_LEFT 13
#define HALL_RIGHT 35 
#define TRIG_FRONT 5  
#define ECHO_FRONT 34
#define TRIG_SIDES 12 
#define ECHO_LEFT 36
#define ECHO_RIGHT 39
#define SERVO_SEED 16
#define SERVO_PLOW 17
#define SERVO_WATER 2 
#define PUMP_PIN 15   
#define BUZZER_PIN 4

#define MODE_MANUAL 0
#define MODE_SEED 1
#define MODE_CARE 2

// NEW: Matching Struct Configuration
struct __attribute__((packed)) Data_Package {
  byte joyX;        
  byte joyY;        
  byte mode;        
  bool trigger;     
  bool eStopActive; 
  bool pumpActive;    
  byte nozzleAngle;   
};

extern Data_Package rxData;
extern byte ackPayload;
extern unsigned long lastReceiveTime;
extern volatile int leftTicks;
extern volatile int rightTicks;
extern Servo seedServo;
extern Servo plowServo;
extern Servo waterServo;
extern int leftDist;
extern int rightDist;

void triggerBuzzer(int times, int duration);
void updateBuzzer();
bool isCriticalFailsafeTriggered();
void stopAll();

#endif