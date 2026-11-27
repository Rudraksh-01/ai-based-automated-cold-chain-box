/*
 * AI-Based Automated Cold Chain Box - firmware
 * Board:     ESP32-S3 (Arduino framework)
 * Libraries: Adafruit SHT31 Library (and its dependency Adafruit BusIO)
 *
 * Keeps the box between 2 C and 8 C for medicines / vaccines:
 *   - reads temperature + humidity from an SHT31 every second
 *   - decides cooling ON/OFF with hysteresis plus a simple trend-based
 *     (predictive) rule: if the box is warming fast, cooling starts early
 *   - raises an alarm when temperature leaves the safe range or the sensor fails
 *   - prints one CSV line per second over Serial for logging
 *
 * ASSUMPTION: cooling is a Peltier module (or similar) switched by a MOSFET/relay,
 *             plus a fan. If your project uses something else, edit the pins and
 *             the decide() function. Replace decide() with your own model if your
 *             project uses a different AI / ML approach.
 *
 * NOTE: pins and thresholds are starting values. Calibrate against a reference
 *       thermometer before relying on the numbers.
 */

#include <Wire.h>
#include <Adafruit_SHT31.h>

// ---------------- Pin map (change to match your wiring) ----------------
const uint8_t PIN_SDA = 8;
const uint8_t PIN_SCL = 9;
const uint8_t PIN_COOLER = 4;   // MOSFET / relay driving the Peltier (HIGH = cooling on)
const uint8_t PIN_FAN = 5;      // heatsink / circulation fan
const uint8_t PIN_ALARM_LED = 6;
const uint8_t PIN_BUZZER = 7;   // active buzzer

// ---------------- Temperature settings (deg C) ----------------
const float SAFE_MIN = 2.0f;     // below this = alarm (risk of freezing)
const float SAFE_MAX = 8.0f;     // above this = alarm
const float COOL_ON_TEMP = 6.0f; // start cooling above this
const float COOL_OFF_TEMP = 4.0f;// stop cooling below this (hysteresis band)

// ---------------- Predictive (trend) settings ----------------
const int TREND_WINDOW = 30;             // samples (~30 s) used to estimate the slope
const float PREDICT_HORIZON_MIN = 3.0f;  // look this many minutes ahead

// ---------------- Timing ----------------
const unsigned long SAMPLE_MS = 1000;
const unsigned long MIN_COOLER_ON_MS = 15000;   // avoid rapid on/off cycling
const unsigned long MIN_COOLER_OFF_MS = 15000;
const unsigned long SENSOR_FAIL_LIMIT = 5;      // consecutive bad reads before sensor-fault

Adafruit_SHT31 sht31 = Adafruit_SHT31();

float history[TREND_WINDOW];
int histCount = 0;
int histIdx = 0;

bool coolerOn = false;
unsigned long lastSwitchMs = 0;
unsigned long lastSampleMs = 0;
unsigned long badReads = 0;
bool sensorFault = false;

// ---------------- Trend estimation ----------------
void pushSample(float t) {
  history[histIdx] = t;
  histIdx = (histIdx + 1) % TREND_WINDOW;
  if (histCount < TREND_WINDOW) histCount++;
}

// Least-squares slope in deg C per minute over the stored window
float slopePerMin() {
  if (histCount < 10) return 0.0f;  // not enough data yet
  int start = (histIdx - histCount + TREND_WINDOW) % TREND_WINDOW;
  float sumX = 0, sumY = 0, sumXY = 0, sumXX = 0;
  for (int i = 0; i < histCount; i++) {
    float x = i * (SAMPLE_MS / 1000.0f);  // seconds
    float y = history[(start + i) % TREND_WINDOW];
    sumX += x; sumY += y; sumXY += x * y; sumXX += x * x;
  }
  float n = histCount;
  float denom = n * sumXX - sumX * sumX;
  if (fabs(denom) < 1e-6f) return 0.0f;
  float slopePerSec = (n * sumXY - sumX * sumY) / denom;
  return slopePerSec * 60.0f;
}

// ---------------- Control decision ----------------
// Returns true if cooling should be ON.
bool decide(float temp, float slope) {
  float predicted = temp + slope * PREDICT_HORIZON_MIN;

  // Warming up: start early if the prediction crosses the cool-on threshold
  if (!coolerOn && (temp > COOL_ON_TEMP || predicted > COOL_ON_TEMP)) return true;

  // Cooling: stop once we are low enough, or the prediction says we will undershoot
  if (coolerOn && (temp < COOL_OFF_TEMP || predicted < SAFE_MIN + 0.5f)) return false;

  return coolerOn;  // otherwise hold the current state
}

void setCooler(bool on) {
  unsigned long now = millis();
  unsigned long held = now - lastSwitchMs;
  if (on == coolerOn) return;
  // enforce minimum on / off times
  if (coolerOn && held < MIN_COOLER_ON_MS) return;
  if (!coolerOn && held < MIN_COOLER_OFF_MS) return;
  coolerOn = on;
  lastSwitchMs = now;
  digitalWrite(PIN_COOLER, on ? HIGH : LOW);
  digitalWrite(PIN_FAN, on ? HIGH : LOW);
}

void setAlarm(bool on) {
  digitalWrite(PIN_ALARM_LED, on ? HIGH : LOW);
  // beep once per second while alarming
  digitalWrite(PIN_BUZZER, (on && ((millis() / 500) % 2 == 0)) ? HIGH : LOW);
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_COOLER, OUTPUT);
  pinMode(PIN_FAN, OUTPUT);
  pinMode(PIN_ALARM_LED, OUTPUT);
  pinMode(PIN_BUZZER, OUTPUT);
  digitalWrite(PIN_COOLER, LOW);
  digitalWrite(PIN_FAN, LOW);

  Wire.begin(PIN_SDA, PIN_SCL);
  if (!sht31.begin(0x44)) {   // use 0x45 if the ADDR pin is pulled high
    Serial.println("ERROR,SHT31 not found");
    sensorFault = true;
  }
  Serial.println("ms,temp_C,humidity_pct,slope_C_per_min,cooler,fan,alarm");
}

void loop() {
  unsigned long now = millis();

  // Keep the alarm buzzer pattern running between samples
  static bool alarmState = false;
  setAlarm(alarmState);

  if (now - lastSampleMs < SAMPLE_MS) return;
  lastSampleMs = now;

  float t = sht31.readTemperature();
  float h = sht31.readHumidity();

  if (isnan(t) || isnan(h)) {
    badReads++;
    if (badReads >= SENSOR_FAIL_LIMIT) sensorFault = true;
  } else {
    badReads = 0;
    sensorFault = false;
    pushSample(t);
  }

  float slope = slopePerMin();

  if (sensorFault) {
    // Fail-safe: alarm and switch cooling off (avoids freezing the contents blindly)
    setCooler(false);
    alarmState = true;
  } else {
    setCooler(decide(t, slope));
    alarmState = (t < SAFE_MIN || t > SAFE_MAX);
  }

  Serial.printf("%lu,%.2f,%.1f,%.2f,%d,%d,%d\n", now, sensorFault ? NAN : t, sensorFault ? NAN : h,
                slope, coolerOn, coolerOn, alarmState);
}
