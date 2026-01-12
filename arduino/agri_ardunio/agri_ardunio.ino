#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <DHT.h>
#include <SoftwareSerial.h>

// ----- Pins -----
#define LM35_PIN A0
#define SOIL_PIN A1
#define DHTPIN   7
#define DHTTYPE  DHT22

#define BUZZER_PIN 6
#define EN1_PIN 5
#define IN1_PIN 4
#define IN2_PIN 3

// UNO <-> ESP8266
// UNO D8 (TX) -> ESP RX (level shifted)
// UNO D9 (RX) <- ESP TX
SoftwareSerial esp(9, 8); // (RX, TX)

LiquidCrystal_I2C lcd(0x27, 16, 2); // change to 0x3F if needed
DHT dht(DHTPIN, DHTTYPE);

// ----- Thresholds (tune these) -----
int   SOIL_DRY_THRESHOLD = 600;   // higher = drier (varies by sensor)
float HIGH_TEMP_ALARM    = 40.0;  // high temp threshold (C)
float LOW_HUM_ALARM      = 20.0;  // low humidity threshold (%)

// Optional hysteresis to avoid rapid beeps if readings hover near threshold
float TEMP_HYST = 1.0;   // C
float HUM_HYST  = 2.0;   // %

// ----- States -----
bool pumpOn  = false;   // pump output state
bool alarmOn = false;   // logical alarm state (for display/telemetry only)
bool autoMode = true;   // auto pump/alarm logic

// Edge-detection memory (for beep-on-change)
bool prevPumpOn   = false;
bool prevTempHigh = false;
bool prevHumLow   = false;

// ----- Beep (non-blocking pulse) -----
bool beepActive = false;
unsigned long beepStartMs = 0;
const unsigned long BEEP_DURATION_MS = 120;

void beepOnce() {
  // Start (or restart) a short beep pulse
  beepActive = true;
  beepStartMs = millis();
  digitalWrite(BUZZER_PIN, LOW);
}

void updateBeep() {
  if (beepActive && (millis() - beepStartMs >= BEEP_DURATION_MS)) {
    digitalWrite(BUZZER_PIN, HIGH);
    beepActive = false;
  }
}

unsigned long lastSend = 0;
const unsigned long SEND_EVERY_MS = 3000;

void setup() {
  Serial.begin(9600);
  esp.begin(9600);

  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(EN1_PIN, OUTPUT);
  pinMode(IN1_PIN, OUTPUT);
  pinMode(IN2_PIN, OUTPUT);

  digitalWrite(BUZZER_PIN, LOW);
  motorStop();

  dht.begin();
  lcd.init();
  lcd.backlight();

  lcd.setCursor(0, 0);
  lcd.print("UNO Ready");
  lcd.setCursor(0, 1);
  lcd.print("Linking ESP..");
}

void loop() {
  // 1) Receive commands from NodeMCU (if any)
  readEspCommands();

  // 2) Read sensors
  float hum = dht.readHumidity();
  float dhtTemp = dht.readTemperature(); // DHT temp (optional use)
  int lmRaw = analogRead(LM35_PIN);
  int soilRaw = analogRead(SOIL_PIN);

  float lmTempC = lm35ToCelsius(lmRaw)-25;

  bool dhtOk = !(isnan(hum) || isnan(dhtTemp));

  // 3) Determine threshold states (with hysteresis to prevent chatter)
  static bool tempHigh = false;
  static bool humLow = false;

  // Temperature high/normal
  if (!tempHigh && lmTempC >= HIGH_TEMP_ALARM) tempHigh = true;
  else if (tempHigh && lmTempC < (HIGH_TEMP_ALARM - TEMP_HYST)) tempHigh = false;

  // Humidity low/normal (only if DHT OK)
  if (dhtOk) {
    if (!humLow && hum <= LOW_HUM_ALARM) humLow = true;
    else if (humLow && hum > (LOW_HUM_ALARM + HUM_HYST)) humLow = false;
  } else {
    // If sensor is not OK, don't flip humLow repeatedly
    // (leave as-is)
  }

  // 4) Auto control logic (optional)
  if (autoMode) {
    // Pump rule: if soil is dry, turn on pump
    pumpOn = (soilRaw >= SOIL_DRY_THRESHOLD);

    // Logical alarm state for LCD/telemetry (NOT for continuous buzzer)
    alarmOn = tempHigh || humLow;
  }

  // 5) Beep ONCE on state changes (pump / temp threshold / humidity threshold)
  bool changed = false;
  if (pumpOn != prevPumpOn) changed = true;
  if (tempHigh != prevTempHigh) changed = true;
  if (humLow != prevHumLow) changed = true;

  if (changed) beepOnce();

  prevPumpOn = pumpOn;
  prevTempHigh = tempHigh;
  prevHumLow = humLow;

  // 6) Apply outputs
  if (pumpOn) motorForward(); else motorStop();

  // IMPORTANT: buzzer is event-based, not continuous
  updateBeep();

  // 7) LCD display
  lcd.setCursor(0, 0);
  lcd.print("LM:");
  lcd.print(lmTempC, 1);
  lcd.print("C ");

  lcd.print("S:");
  lcd.print(soilRaw);
  lcd.print("   ");

  lcd.setCursor(0, 1);
  lcd.print("H:");
  if (dhtOk) lcd.print(hum, 0); else lcd.print("--");
  lcd.print("% ");

  lcd.print(pumpOn ? "P:ON " : "P:OFF");
  // show logical alarm state
  lcd.print(alarmOn ? "A:1" : "A:0");
  
  // 8) Send telemetry to NodeMCU every few seconds
  if (millis() - lastSend >= SEND_EVERY_MS) {
    lastSend = millis();
    sendTelemetryToEsp(lmTempC, dhtOk ? dhtTemp : NAN, dhtOk ? hum : NAN, soilRaw);
  }
  delay(1500);
}

// ----- Helpers -----

float lm35ToCelsius(int adc) {
  // UNO ADC: 0-1023 maps to 0-5V
  // LM35: 10mV per °C
  float voltage = (adc * 5.0) / 1023.0;
  return voltage * 100.0; // (V / 0.01) = V*100
}

void motorForward() {
  digitalWrite(EN1_PIN, HIGH);
  digitalWrite(IN1_PIN, HIGH);
  digitalWrite(IN2_PIN, LOW);
}

void motorStop() {
  digitalWrite(EN1_PIN, LOW);
  digitalWrite(IN1_PIN, LOW);
  digitalWrite(IN2_PIN, LOW);
}

void sendTelemetryToEsp(float lmTemp, float dhtTemp, float hum, int soil) {
  // Format: LM=..;DT=..;H=..;SOIL=..;PUMP=..;ALARM=..;AUTO=..
  esp.print("LM="); esp.print(lmTemp, 2); esp.print(";");
  esp.print("DT=");
  if (isnan(dhtTemp)) esp.print("NA"); else esp.print(dhtTemp, 2);
  esp.print(";");
  esp.print("H=");
  if (isnan(hum)) esp.print("NA"); else esp.print(hum, 2);
  esp.print(";");
  esp.print("SOIL="); esp.print(soil); esp.print(";");
  esp.print("PUMP="); esp.print(pumpOn ? 1 : 0); esp.print(";");
  esp.print("ALARM="); esp.print(alarmOn ? 1 : 0); esp.print(";");
  esp.print("AUTO="); esp.print(autoMode ? 1 : 0);
  esp.print("\n");

  Serial.println("Sent->ESP: telemetry");
}

void readEspCommands() {
  static String line = "";
  while (esp.available()) {
    char c = esp.read();
    if (c == '\n') {
      line.trim();
      if (line.length() > 0) applyCommandLine(line);
      line = "";
    } else {
      line += c;
    }
  }
}

void applyCommandLine(const String& cmd) {
  // Expected example: "PUMP=1;ALARM=0;AUTO=0"
  // AUTO=0 means manual control from app

  bool oldPump = pumpOn;
  bool oldAlarm = alarmOn;
  bool oldAuto = autoMode;

  int p = cmd.indexOf("PUMP=");
  if (p >= 0) pumpOn = cmd.charAt(p + 5) == '1';

  int a = cmd.indexOf("ALARM=");
  if (a >= 0) alarmOn = cmd.charAt(a + 6) == '1';

  int m = cmd.indexOf("AUTO=");
  if (m >= 0) autoMode = cmd.charAt(m + 5) == '1';

  // Beep once if remote command actually changed something
  if (pumpOn != oldPump || alarmOn != oldAlarm || autoMode != oldAuto) {
    beepOnce();
  }

  Serial.print("ESP->UNO: ");
  Serial.println(cmd);
}
