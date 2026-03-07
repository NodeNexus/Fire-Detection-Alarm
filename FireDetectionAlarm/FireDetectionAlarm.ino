/*
 * ESP32 fire alarm
 * Watches a flame sensor, an MQ-2 smoke sensor and a DHT22. Any one of them can
 * raise the alarm, and the alarm still works if the screen or another sensor fails.
 *
 * A learning project. It does not replace a certified smoke detector.
 */
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <DHT.h>

constexpr uint8_t DHT_PIN = 4;
constexpr uint8_t FLAME_PIN = 5;   // LM393 module D0, low when it sees a flame
constexpr uint8_t SMOKE_PIN = 34;  // MQ-2 A0 through a 10k/20k divider (the module outputs up to 5 V)
constexpr uint8_t BUZZER_PIN = 25, LED_PIN = 26;

constexpr uint32_t SMOKE_ALARM_MV = 1200;  // calibrate: note the clean-air value and add about 500
constexpr uint32_t SMOKE_CLEAR_MV = 1000;  // lower than the alarm level, so it does not flicker
constexpr uint32_t SMOKE_MISSING_MV = 20;
constexpr float HEAT_ALARM_C = 57;         // where common heat detectors trip
constexpr uint32_t WARMUP_MS = 60000;      // the MQ-2 reads high until its heater settles
constexpr uint32_t HOLD_MS = 10000;        // keep sounding this long after the last trigger

Adafruit_SSD1306 display(128, 64, &Wire, -1);
DHT dht(DHT_PIN, DHT22);
bool screenFound = false, flame = false, smoke = false, heat = false, alarmOn = false;
float temperature = NAN, humidity = NAN;
uint32_t smokeMv = 0, lastTrigger = 0;

void readFast() {
  static uint8_t flameCount = 0;
  flameCount = digitalRead(FLAME_PIN) == LOW ? min(flameCount + 1, 3) : 0;  // ignore single blips
  flame = flameCount == 3;

  uint32_t total = 0;
  for (int i = 0; i < 8; i++) total += analogReadMilliVolts(SMOKE_PIN);
  smokeMv = total / 8;
  smoke = millis() >= WARMUP_MS && smokeMv > (smoke ? SMOKE_CLEAR_MV : SMOKE_ALARM_MV);
}

void readSlow() {
  temperature = dht.readTemperature();
  humidity = dht.readHumidity();
  heat = temperature >= HEAT_ALARM_C;  // a failed reading (NaN) is never "hot"
}

void updateAlarm() {
  if (flame || smoke || heat) {
    if (!alarmOn) Serial.printf("ALARM:%s%s%s\n", flame ? " flame" : "", smoke ? " smoke" : "", heat ? " heat" : "");
    alarmOn = true;
    lastTrigger = millis();
  } else if (alarmOn && millis() - lastTrigger >= HOLD_MS) {
    alarmOn = false;
    Serial.println("Alarm cleared.");
  }
  digitalWrite(LED_PIN, alarmOn ? HIGH : LOW);
  digitalWrite(BUZZER_PIN, alarmOn && (millis() / 250) % 2 == 0 ? HIGH : LOW);
}

void draw() {
  if (!screenFound) return;
  display.clearDisplay();
  if (alarmOn) display.fillScreen(SSD1306_WHITE);
  display.setTextColor(alarmOn ? SSD1306_BLACK : SSD1306_WHITE);
  display.setTextSize(2);
  display.setCursor(4, 4);
  display.print(alarmOn ? "FIRE" : "Normal");
  display.setTextSize(1);

  display.setCursor(4, 28);
  if (alarmOn) display.printf("%s%s%s", flame ? "Flame " : "", smoke ? "Smoke " : "", heat ? "Heat" : "");
  else if (millis() < WARMUP_MS) display.printf("Smoke ready in %lus", (unsigned long)((WARMUP_MS - millis()) / 1000));

  display.setCursor(4, 42);
  if (isnan(temperature)) display.print("Heat sensor missing");
  else display.printf("%.1f C  %.0f%% RH", temperature, humidity);
  display.setCursor(4, 54);
  if (smokeMv < SMOKE_MISSING_MV) display.print("Smoke sensor missing");
  else display.printf("Smoke %lu mV", (unsigned long)smokeMv);
  display.display();
}

void setup() {
  Serial.begin(115200);
  pinMode(FLAME_PIN, INPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(LED_PIN, OUTPUT);
  dht.begin();
  screenFound = display.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  if (!screenFound) Serial.println("No OLED found. The alarm works without it.");

  digitalWrite(BUZZER_PIN, HIGH);  // a short chirp proves the buzzer works
  delay(80);
  digitalWrite(BUZZER_PIN, LOW);
}

void loop() {
  static uint32_t lastFast = 0, lastSlow = 0, lastLog = 0;
  const uint32_t now = millis();
  if (now - lastFast >= 50) {
    lastFast = now;
    readFast();
    updateAlarm();
  }
  if (now - lastSlow >= 2000) {
    lastSlow = now;
    readSlow();
    draw();
  }
  if (now - lastLog >= 5000) {
    lastLog = now;
    Serial.printf("%.1f C, %.0f %%, smoke %lu mV, flame %s\n", temperature, humidity, (unsigned long)smokeMv, flame ? "yes" : "no");
  }
}
