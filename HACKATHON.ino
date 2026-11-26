// --- INSERT YOUR BLYNK CONFIGURATION HERE ---
#define BLYNK_TEMPLATE_ID   "TMPL39WfSFz0V"
#define BLYNK_TEMPLATE_NAME "Steep Farm Irrigation"
#define BLYNK_AUTH_TOKEN    "ADWG1Wr2N-uZ2moxwqzix1Y9_P_jpLrf"

#include <WiFi.h>
#include <WiFiClient.h>
#include <BlynkSimpleEsp32.h>
#include <DHT.h>

// --- WI-FI CREDENTIALS ---
// NOTE: ESP32 only supports 2.4 GHz Wi-Fi (Mobile hotspots work great)
char ssid[] = "Taj";
char pass[] = "123456789"   ;

// --- SENSOR PINS ---
#define DHTPIN 4
#define DHTTYPE DHT11
DHT dht(DHTPIN, DHTTYPE);

const int SOIL_UPPER_PIN = 32; 
const int SOIL_LOWER_PIN = 33; 
const int MQ135_PIN      = 34; 

// --- RELAY ACTUATOR PINS ---
const int VALVE_PINS[4]  = {27, 14, 18, 19}; // Valves 1, 2, 3, 4
const int PUMP1_PIN      = 25;                // Motor 1 (Primary)
const int PUMP2_PIN      = 26;                // Motor 2 (Backup)

// --- SENSOR CALIBRATION (ESP32 12-Bit ADC) ---
const int DRY_ADC = 3300; 
const int WET_ADC = 1400; 
const int DUST_ALERT_THRESHOLD = 2200;

// --- STATE VARIABLES ---
bool upperActive = false;
bool lowerActive = false;
bool pump1Failed = false;

BlynkTimer timer;

// Function to map raw ADC to moisture percentage
float getMoisture(int pin, int &rawOut) {
  rawOut = analogRead(pin);
  int clamped = constrain(rawOut, WET_ADC, DRY_ADC);
  return (float)map(clamped, DRY_ADC, WET_ADC, 0, 100);
}

// Remote manual failover switch from Blynk app (V6)
BLYNK_WRITE(V6) {
  int switchVal = param.asInt();
  pump1Failed = (switchVal == 1);
  if (pump1Failed) {
    Serial.println(F("\n>>> [BLYNK COMMAND]: Motor 1 Disabled! Motor 2 Activated <<<"));
  } else {
    Serial.println(F("\n>>> [BLYNK COMMAND]: Motor 1 Restored to Normal <<<\n"));
  }
}

// Periodic function: runs every 2 seconds without blocking Wi-Fi
void runSystemCycle() {
  int rawUpper = 0, rawLower = 0;
  float mUpper = getMoisture(SOIL_UPPER_PIN, rawUpper);
  float mLower = getMoisture(SOIL_LOWER_PIN, rawLower);
  int mqVal    = analogRead(MQ135_PIN);
  float temp   = dht.readTemperature();
  float hum    = dht.readHumidity();

  // 1. Upper Slope Logic (<35% turns ON, >=45% turns OFF)
  if (mUpper < 35.0) {
    upperActive = true;
    digitalWrite(VALVE_PINS[0], LOW);
    digitalWrite(VALVE_PINS[1], LOW);
  } else if (mUpper >= 45.0) {
    upperActive = false;
    digitalWrite(VALVE_PINS[0], HIGH);
    digitalWrite(VALVE_PINS[1], HIGH);
  }

  // 2. Lower Slope Logic (<35% turns ON, >=45% turns OFF)
  if (mLower < 35.0) {
    lowerActive = true;
    digitalWrite(VALVE_PINS[2], LOW);
    digitalWrite(VALVE_PINS[3], LOW);
  } else if (mLower >= 45.0) {
    lowerActive = false;
    digitalWrite(VALVE_PINS[2], HIGH);
    digitalWrite(VALVE_PINS[3], HIGH);
  }

  // 3. Pumping Redundancy Execution
  bool needPumping = (upperActive || lowerActive);
  String pumpStatusStr = "";

  if (needPumping) {
    if (!pump1Failed) {
      digitalWrite(PUMP1_PIN, LOW);  // Motor 1 ON
      digitalWrite(PUMP2_PIN, HIGH); // Motor 2 OFF
      pumpStatusStr = "MOTOR 1 (Primary)";
    } else {
      digitalWrite(PUMP1_PIN, HIGH); // Motor 1 OFF
      digitalWrite(PUMP2_PIN, LOW);  // Motor 2 ON (Backup)
      pumpStatusStr = "MOTOR 2 [FAILOVER]";
    }
  } else {
    digitalWrite(PUMP1_PIN, HIGH);
    digitalWrite(PUMP2_PIN, HIGH);
    pumpStatusStr = "STANDBY (Zones Wet)";
  }

  // 4. Send Telemetry to Blynk Cloud
  Blynk.virtualWrite(V0, (int)mUpper);
  Blynk.virtualWrite(V1, (int)mLower);
  if (!isnan(temp)) Blynk.virtualWrite(V2, temp);
  if (!isnan(hum))  Blynk.virtualWrite(V3, hum);
  Blynk.virtualWrite(V4, mqVal);
  Blynk.virtualWrite(V5, pumpStatusStr);
  Blynk.virtualWrite(V7, upperActive ? "OPEN [ACTIVE]" : "CLOSED");
  Blynk.virtualWrite(V8, lowerActive ? "OPEN [ACTIVE]" : "CLOSED");

  // 5. Local Serial Telemetry
  Serial.print(F("U: ")); Serial.print(mUpper, 0);
  Serial.print(F("% | L: ")); Serial.print(mLower, 0);
  Serial.print(F("% | Pump: ")); Serial.println(pumpStatusStr);
}

void setup() {
  Serial.begin(115200);
  dht.begin();

  // Initialize relays to HIGH (OFF)
  for (int i = 0; i < 4; i++) {
    pinMode(VALVE_PINS[i], OUTPUT);
    digitalWrite(VALVE_PINS[i], HIGH);
  }
  pinMode(PUMP1_PIN, OUTPUT);
  digitalWrite(PUMP1_PIN, HIGH);
  pinMode(PUMP2_PIN, OUTPUT);
  digitalWrite(PUMP2_PIN, HIGH);

  // Connect to Wi-Fi and Blynk Cloud
  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);

  // Set 2-second timer loop
  timer.setInterval(2000L, runSystemCycle);
}

void loop() {
  Blynk.run();
  timer.run();
}
if (moisture < 40)
 {

  digitalWrite(MAIN_MOTOR, ON);
  digitalWrite(BACKUP_MOTOR, OFF);

  if (flowDetected) {
    // Main motor working
    digitalWrite(MAIN_MOTOR, ON);
    digitalWrite(BACKUP_MOTOR, OFF);
  }
  else {
    // Main motor failure
    digitalWrite(MAIN_MOTOR, OFF);
    digitalWrite(BACKUP_MOTOR, ON);
  }

}
else {
  digitalWrite(MAIN_MOTOR, OFF);
  digitalWrite(BACKUP_MOTOR, OFF);
}