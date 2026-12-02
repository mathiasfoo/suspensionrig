#include <PID_v1.h>

// --- Motor & Sensor Pins ---
int RPWM_Pin = 9;
int LPWM_Pin = 10;
const int hallPin = 2;

// --- Potentiometer Displacement Sensor Pins ---
const int potPin1 = A0; // Wheel Plate
const int potPin2 = A1; // Chassis Plate
const int potPin3 = A2; // Road Plate
const float SENSOR_STROKE_MM = 50.0;

// --- High-Resolution Timing Variables ---
volatile unsigned long lastPulseTime = 0;
volatile unsigned long pulseInterval = 0;
volatile bool newPulse = false;

// --- PID Variables ---
double Setpoint, Input, Output;
double Kp = 0.1, Ki = 0.4, Kd = 0.0;
PID myPID(&Input, &Output, &Setpoint, Kp, Ki, Kd, DIRECT);

// --- Timers & Staircase Parameters ---
unsigned long lastPrintTime = 0;
unsigned long lastStepTime = 0;
unsigned long lastRampTime = 0;

// CHANGED: Hold each step for 5 seconds to ensure steady-state
const unsigned long stepDuration = 5000; 

double targetHz = 1.0;          // Start at 1.0 Hz
double currentDisplayHz = 1.0;  // Smoothly ramps up
double maxTargetHz = 12.0;      // Stop at 11.0 Hz max

bool testComplete = false;      // Flag to stop automatically

// --- Interrupt Service Routine ---
void measurePeriod() {
  unsigned long currentTime = micros();
  if (currentTime - lastPulseTime > 10000) { 
    pulseInterval = currentTime - lastPulseTime;
    lastPulseTime = currentTime;
    newPulse = true;
  }
}

void setup() {
  Serial.begin(500000);
  while (!Serial) { ; }
  
  pinMode(RPWM_Pin, OUTPUT);
  pinMode(LPWM_Pin, OUTPUT);
  digitalWrite(LPWM_Pin, LOW);
  pinMode(hallPin, INPUT_PULLUP); 
  
  pinMode(potPin1, INPUT);
  pinMode(potPin2, INPUT);
  pinMode(potPin3, INPUT);
  
  attachInterrupt(digitalPinToInterrupt(hallPin), measurePeriod, FALLING); 

  Setpoint = targetHz * 60.0; // Start at 1.0 Hz (60 RPM)
  
  myPID.SetOutputLimits(0, 255); // Allow motor to drop to minimum speeds
  myPID.SetMode(AUTOMATIC);

  // CSV HEADER FOR EXCEL
  Serial.println("Time_ms,Target_Hz,Actual_Hz,Wheel_Plate(A0),Chassis_Plate(A1),Road_Plate(A2)");

  delay(2000); 
  lastStepTime = millis(); 
  lastRampTime = millis();
}

void loop() {
  if (testComplete) return; // Freezes the loop when the test is done

  // 1. Staircase Timer (10 seconds per step)
  if (millis() - lastStepTime >= stepDuration) { 
    if (targetHz < maxTargetHz) {
      targetHz += 0.25; // CHANGED: Increment by 0.25 Hz for higher resolution
    } else {
      // Reached 11.0 Hz and held. End test.
      testComplete = true;
      analogWrite(RPWM_Pin, 0); 
      Serial.println("TEST_COMPLETE,0,0,0,0,0");
      return; 
    }
    lastStepTime = millis();
  }

  // 2. Smooth Ramp Filter
  if (millis() - lastRampTime >= 20) {
    if (currentDisplayHz < targetHz) {
      currentDisplayHz += 0.02; 
      if (currentDisplayHz > targetHz) currentDisplayHz = targetHz;
    }
    Setpoint = currentDisplayHz * 60.0;
    lastRampTime = millis();
  }

  // 3. Update Hall Sensor Input
  if (newPulse) {
    noInterrupts();
    unsigned long intervalCopy = pulseInterval;
    newPulse = false;
    interrupts();

    float hz = 1000000.0 / intervalCopy;
    Input = hz * 60.0; 
  }
  
  if (micros() - lastPulseTime > 1000000) {
    Input = 0;
  }

  // 4. Potentiometers
  float pos1 = (analogRead(potPin1) / 1023.0) * SENSOR_STROKE_MM;
  float pos2 = (analogRead(potPin2) / 1023.0) * SENSOR_STROKE_MM;
  float pos3 = (analogRead(potPin3) / 1023.0) * SENSOR_STROKE_MM;

  // 5. PID & Motor
  myPID.Compute();
  analogWrite(RPWM_Pin, Output);

  // 6. Print CSV Data for Excel (5ms intervals)
  if (millis() - lastPrintTime >= 5) {
    lastPrintTime = millis();
    
    Serial.print(millis()); Serial.print(",");
    Serial.print(currentDisplayHz, 2); Serial.print(",");
    Serial.print(Input / 60.0, 2); Serial.print(",");
    Serial.print(pos1, 2); Serial.print(",");
    Serial.print(pos2, 2); Serial.print(",");
    Serial.println(pos3, 2);
  }
}