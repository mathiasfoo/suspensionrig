const int CHASSIS_PIN = A1;
const float SENSOR_STROKE_MM = 50.0;

unsigned long startTime = 0;
unsigned long lastPrintTime = 0;
bool isRecording = false;
bool testComplete = false;

void setup() {
  Serial.begin(500000);
  while (!Serial) { ; }
  
  pinMode(CHASSIS_PIN, INPUT);
  
  Serial.println("Get Ready! Pull the chassis up or down and HOLD IT.");
  Serial.println("Recording starts in 5 seconds...");
  delay(5000); // 5 seconds to pull and hold
  
  Serial.println("LEAVE IT! (Release now)");
  Serial.println("Time_ms,Chassis_Position_mm");
  
  startTime = millis();
  isRecording = true;
}

void loop() {
  if (testComplete) return; // Freezes the Arduino completely once done!

  if (isRecording) {
    // Sample every 5ms (200 Hz)
    if (millis() - lastPrintTime >= 5) {
      lastPrintTime = millis();
      
      float rawValue = analogRead(CHASSIS_PIN);
      float chassisDisplacementMM = (rawValue / 1023.0) * SENSOR_STROKE_MM;
      
      // Print the time elapsed and the position
      Serial.print(millis() - startTime);
      Serial.print(",");
      Serial.println(chassisDisplacementMM, 2);
    }

    // Stop recording exactly 3 seconds after starting
    if (millis() - startTime > 3000) {
      isRecording = false;
      testComplete = true;
      Serial.println("TEST COMPLETE. Copy the data above!");
    }
  }
}