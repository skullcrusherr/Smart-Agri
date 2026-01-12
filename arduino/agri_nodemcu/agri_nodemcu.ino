// agri_nodemcu.ino (NodeMCU / ESP8266) - uses SoftwareSerial to UNO + Firebase anonymous auth
#include <ESP8266WiFi.h>
#include <SoftwareSerial.h>
#include <Firebase_ESP_Client.h>

// ---------------- WiFi ----------------
#define WIFI_SSID     "agri"
#define WIFI_PASSWORD "123456789"

// ---------------- Firebase ----------------
// API key is OK to embed for client-side auth flows, but treat it as project config (not a secret).
#define API_KEY "AIzaSyC2E64UrbJ4mAQ2-lb216Q-Ld-kxN5lYAY"

// IMPORTANT: For Firebase ESP Client, database_url should be the host (no https://)
#define DATABASE_HOST "smart-agri-a533f-default-rtdb.asia-southeast1.firebasedatabase.app"

// Path where data will be written
String deviceId = "device1";

// ---------------- UNO serial (SoftwareSerial) ----------------
// D5(GPIO14)=RX (from UNO TX), D6(GPIO12)=TX (to UNO RX)
SoftwareSerial unoSer(D5, D6); // (RX, TX)

// ---------------- Firebase objects ----------------
FirebaseData fbdo;
FirebaseAuth auth;
FirebaseConfig config;

// ---------------- Timing ----------------
unsigned long lastPushMs = 0;
const unsigned long PUSH_MS = 3000;

String rxLine;

// Parsed telemetry
float lm=0, dt=0, h=0;
int soil=0, pump=0, alarm=0, autoMode=0;

bool parseTelemetry(const String& line)
{
  // Expected: LM=...;DT=...;H=...;SOIL=...;PUMP=...;ALARM=...;AUTO=...
  float _lm=lm, _dt=dt, _h=h;
  int _soil=soil, _pump=pump, _alarm=alarm, _auto=autoMode;

  int start = 0;
  while (start < line.length())
  {
    int sep = line.indexOf(';', start);
    String part = (sep == -1) ? line.substring(start) : line.substring(start, sep);
    part.trim();

    int eq = part.indexOf('=');
    if (eq > 0)
    {
      String key = part.substring(0, eq); key.trim(); key.toUpperCase();
      String val = part.substring(eq + 1); val.trim();

      if (key == "LM") _lm = val.toFloat();
      else if (key == "DT") _dt = val.toFloat();
      else if (key == "H") _h = val.toFloat();
      else if (key == "SOIL") _soil = val.toInt();
      else if (key == "PUMP") _pump = val.toInt();
      else if (key == "ALARM") _alarm = val.toInt();
      else if (key == "AUTO") _auto = val.toInt();
    }

    if (sep == -1) break;
    start = sep + 1;
  }

  lm=_lm; dt=_dt; h=_h; soil=_soil; pump=_pump; alarm=_alarm; autoMode=_auto;
  return true;
}

void sendCommandToUNO(int pumpCmd, int alarmCmd, int autoCmd)
{
  // Always end with \n so UNO parses it as one line
  unoSer.print("PUMP=");  unoSer.print(pumpCmd);
  unoSer.print(";ALARM=");unoSer.print(alarmCmd);
  unoSer.print(";AUTO="); unoSer.print(autoCmd);
  unoSer.print('\n');

  Serial.print("ESP->UNO CMD: PUMP="); Serial.print(pumpCmd);
  Serial.print(";ALARM="); Serial.print(alarmCmd);
  Serial.print(";AUTO=");  Serial.println(autoCmd);
}

void connectWiFi()
{
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  Serial.print("WiFi connecting");
  while (WiFi.status() != WL_CONNECTED)
  {
    delay(500);
    Serial.print(".");
  }
  Serial.println();
  Serial.print("WiFi connected. IP: ");
  Serial.println(WiFi.localIP());
}

void setupFirebase()
{
  config.api_key = API_KEY;
  config.database_url = DATABASE_HOST;

  // Anonymous sign-in (no need to create users manually in console)
  if (!Firebase.signUp(&config, &auth, "", ""))
  {
    Serial.print("Firebase signUp failed: ");
    Serial.println(config.signer.signupError.message.c_str());
  }

  Firebase.begin(&config, &auth);
  Firebase.reconnectWiFi(true);

  Serial.println("Firebase started.");
}

bool pushToFirebase()
{
  FirebaseJson json;
  json.set("light", lm);
  json.set("temp", dt);
  json.set("humidity", h);
  json.set("soil", soil);
  json.set("pump", pump);
  json.set("alarm", alarm);
  json.set("auto", autoMode);
  json.set("ts", (int) (millis()/1000));

  String path = "/devices/" + deviceId + "/current";

  if (!Firebase.RTDB.setJSON(&fbdo, path.c_str(), &json))
  {
    Serial.print("Firebase setJSON failed: ");
    Serial.println(fbdo.errorReason());
    return false;
  }

  Serial.println("Firebase setJSON OK");
  return true;
}

void setup()
{
  Serial.begin(115200);
  delay(200);
  Serial.println();

  unoSer.begin(9600);
  Serial.println("ESP started. Listening UNO on SoftwareSerial @9600.");

  connectWiFi();
  setupFirebase();

  // Example: put UNO in AUTO mode initially
  sendCommandToUNO(0, 0, 1);
}

void loop()
{
  // Read telemetry lines from UNO
  while (unoSer.available())
  {
    char c = (char)unoSer.read();
    if (c == '\r') continue;

    if (c == '\n')
    {
      String line = rxLine;
      rxLine = "";
      line.trim();

      if (line.length())
      {
        Serial.print("UNO->ESP RAW: ");
        Serial.println(line);

        parseTelemetry(line);
      }
    }
    else
    {
      if (rxLine.length() < 200) rxLine += c;
    }
  }

  // Push to Firebase every PUSH_MS
  if (millis() - lastPushMs >= PUSH_MS)
  {
    lastPushMs = millis();
    pushToFirebase();
  }

  // (Optional) if you want manual control, send AUTO=0
  // sendCommandToUNO(0, 0, 0);

  delay(10);
}
