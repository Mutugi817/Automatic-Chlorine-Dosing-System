#include <LiquidCrystal.h>


const int SENSOR_PIN = A0;   // Sensor pin
const int RELAY_PIN  = 7;    // Relay control
const int BUZZER_PIN = 8;    // Piezo buzzer

const int RED_PIN    = 10;   // RGB LED Red
const int GREEN_PIN  = 9;    // RGB LED Green
const int BLUE_PIN   = 6;    // RGB LED Blue

// LCD pins: RS, E, D4, D5, D6, D7
LiquidCrystal lcd(12, 11, 5, 4, 3, 2);

// -----------------------------
// SYSTEM THRESHOLDS
// Adjust these after real sensor calibration
// -----------------------------
const int LOW_THRESHOLD    = 300;  // Below this = low chlorine -> dose
const int IDEAL_THRESHOLD  = 450;  // Between LOW and IDEAL = ideal
// Above IDEAL_THRESHOLD = danger / too high chlorine

// -----------------------------
// MOVING AVERAGE FILTER
// -----------------------------
const int numReadings = 10;
int readings[numReadings];
int readIndex = 0;
long total = 0;
int filteredValue = 0;

// -----------------------------
// TIMING VARIABLES
// -----------------------------
unsigned long previousLCDMillis = 0;
unsigned long previousBuzzerMillis = 0;
unsigned long dosingStartMillis = 0;

const unsigned long lcdInterval = 500;          // LCD refresh every 500 ms
const unsigned long buzzerInterval = 500;       // Buzzer beep toggle interval
const unsigned long maxDosingTime = 30000;      // 30 seconds fail-safe

bool dosingActive = false;
bool pumpError = false;
bool buzzerState = false;

// -----------------------------
// FUNCTION DECLARATIONS
// -----------------------------
void setRGB(bool red, bool green, bool blue);
void stopPump();
void startPump();
void updateLCD(const char* statusText, int sensorValue, float chlorinePPM);
void handleBuzzer(bool enableBeep, bool continuousTone);
float mapSensorToPPM(int sensorValue);

// -----------------------------
// SETUP
// -----------------------------
void setup() {
  pinMode(RELAY_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  pinMode(RED_PIN, OUTPUT);
  pinMode(GREEN_PIN, OUTPUT);
  pinMode(BLUE_PIN, OUTPUT);

  lcd.begin(16, 2);

  // Initialize readings array
  for (int i = 0; i < numReadings; i++) {
    readings[i] = 0;
  }

  stopPump();
  noTone(BUZZER_PIN);
  setRGB(false, false, false);

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Pool System Init");
  lcd.setCursor(0, 1);
  lcd.print("Please Wait...");
  delay(2000);
  lcd.clear();
}

// -----------------------------
// MAIN LOOP
// -----------------------------
void loop() {
  unsigned long currentMillis = millis();

  // -------- Read and filter sensor --------
  total = total - readings[readIndex];
  readings[readIndex] = analogRead(SENSOR_PIN);
  total = total + readings[readIndex];
  readIndex = (readIndex + 1) % numReadings;
  filteredValue = total / numReadings;

  float chlorinePPM = mapSensorToPPM(filteredValue);

  // -------- Control logic --------
  const char* statusText = "";

  // FAIL-SAFE: Pump has run too long
  if (dosingActive && (currentMillis - dosingStartMillis >= maxDosingTime)) {
    stopPump();
    pumpError = true;
    statusText = "ERR:PUMP STOP";
    setRGB(true, false, true); // Purple
    handleBuzzer(true, false); // Beeping warning
  }
  else if (pumpError) {
    statusText = "ERR:PUMP STOP";
    setRGB(true, false, true); // Purple
    handleBuzzer(true, false); // Beeping warning

    // Auto-reset error when chlorine returns to normal/ideal zone
    if (filteredValue >= LOW_THRESHOLD && filteredValue <= IDEAL_THRESHOLD) {
      pumpError = false;
      noTone(BUZZER_PIN);
    }
  }
  else {
    // Normal operation
    if (filteredValue < LOW_THRESHOLD) {
      // Low chlorine -> dose
      statusText = "STATUS:DOSING";
      setRGB(false, false, true); // Blue
      handleBuzzer(true, true);

      if (!dosingActive) {
        startPump();
        dosingStartMillis = currentMillis;
      }
    }
    else if (filteredValue >= LOW_THRESHOLD && filteredValue <= IDEAL_THRESHOLD) {
      // Ideal chlorine
      statusText = "STATUS:IDEAL ";
      stopPump();
      setRGB(false, true, false); // Green
      handleBuzzer(false, false);
    }
    else {
      // Danger: too much chlorine
      statusText = "STATUS:DANGER";
      stopPump();
      setRGB(true, false, false); // Red
      handleBuzzer(false, false);   // Continuous buzzer
    }
  }

  // -------- LCD update --------
  if (currentMillis - previousLCDMillis >= lcdInterval) {
    previousLCDMillis = currentMillis;
    updateLCD(statusText, filteredValue, chlorinePPM);
  }
}

// -----------------------------
// FUNCTION DEFINITIONS
// -----------------------------

void startPump() {
  digitalWrite(RELAY_PIN, HIGH);   // Change to LOW if your Tinkercad relay is active-low
  dosingActive = true;
}

void stopPump() {
  digitalWrite(RELAY_PIN, LOW);    // Change to HIGH if your Tinkercad relay is active-low
  dosingActive = false;
}

void setRGB(bool red, bool green, bool blue) {
  digitalWrite(RED_PIN, red ? HIGH : LOW);
  digitalWrite(GREEN_PIN, green ? HIGH : LOW);
  digitalWrite(BLUE_PIN, blue ? HIGH : LOW);
}

void handleBuzzer(bool enableBeep, bool continuousTone) {
  unsigned long currentMillis = millis();

  if (!enableBeep) {
    noTone(BUZZER_PIN);
    buzzerState = false;
    return;
  }

  if (continuousTone) {
    tone(BUZZER_PIN, 1000);
  } else {
    if (currentMillis - previousBuzzerMillis >= buzzerInterval) {
      previousBuzzerMillis = currentMillis;
      buzzerState = !buzzerState;

      if (buzzerState) {
        tone(BUZZER_PIN, 1000);
      } else {
        noTone(BUZZER_PIN);
      }
    }
  }
}

void updateLCD(const char* statusText, int sensorValue, float chlorinePPM) {
  lcd.clear();

  lcd.setCursor(0, 0);
  lcd.print("Cl:");
  lcd.print(chlorinePPM, 1);
  lcd.print("ppm");

  lcd.setCursor(11, 0);
  lcd.print("A:");
  lcd.print(sensorValue);

  lcd.setCursor(0, 1);
  lcd.print(statusText);
}

float mapSensorToPPM(int sensorValue) {
  // Simulated conversion:
  // 0 -> 0.0 ppm
  // 1023 -> 5.0 ppm
  return (sensorValue / 1023.0) * 5.0;
}


// Short form code 

#include <LiquidCrystal.h>

// Pins
const int SENSOR_PIN = A0;
const int RELAY_PIN  = 7;
const int BUZZER_PIN = 8;
const int RED_PIN    = 10;
const int GREEN_PIN  = 9;
const int BLUE_PIN   = 6;

// LCD: RS, E, D4, D5, D6, D7
LiquidCrystal lcd(12, 11, 5, 4, 3, 2);

// Thresholds
const int LOW_THRESHOLD   = 370;
const int IDEAL_THRESHOLD = 450;

void setup() {
  pinMode(RELAY_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(RED_PIN, OUTPUT);
  pinMode(GREEN_PIN, OUTPUT);
  pinMode(BLUE_PIN, OUTPUT);
  
  lcd.begin(16, 2);
  lcd.print("System Ready");
  delay(1000);
}

void loop() {
  int val = analogRead(SENSOR_PIN);
  float ppm = (val / 1024.0) * 5.0; // Simple conversion

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("PPM: "); lcd.print(ppm, 1);
  lcd.setCursor(0, 1);

  // Logic Tree
  if (val < LOW_THRESHOLD) {
    // LOW: Dose Chlorine
    updateSystem("DOSING", LOW, LOW, HIGH, HIGH, 1000); 
  } 
  else if (val <= IDEAL_THRESHOLD) {
    // IDEAL: All good
    updateSystem("IDEAL", LOW, HIGH, LOW, LOW, 0);
  } 
  else {
    // DANGER: Too high
    updateSystem("DANGER", HIGH, LOW, LOW, LOW, 0);
  }

  delay(500); // Simple refresh rate
}

// Helper to set LED, Relay, and Buzzer all at once
void updateSystem(const char* msg, bool r, bool g, bool b, bool relay, int hz) {
  lcd.print(msg);
  digitalWrite(RED_PIN, r);
  digitalWrite(GREEN_PIN, g);
  digitalWrite(BLUE_PIN, b);
  digitalWrite(RELAY_PIN, relay);
  
  if (hz > 0) tone(BUZZER_PIN, hz);
  else noTone(BUZZER_PIN);
}