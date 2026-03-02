#include <WiFi.h>
#include <WebServer.h>
#include <ESP32Servo.h>

const char* ssid = "ratatuille";
const char* password = "remy1234";

int servo1Pin = D1; 
int servo2Pin = D4;

Servo servo1;
Servo servo2;
WebServer server(80);

// שימוש ב-volatile קריטי לסנכרון בין השרת ללולאת התנועה
volatile bool isRunning = true;
int speedFactor = 100;
int minLimit = 20;
int maxLimit = 160;

// משתני תנועה
float currentPos1 = 90, targetPos1 = 90;
unsigned long lastMoveTime1 = 0, waitStartTime1 = 0, waitDuration1 = 0;
bool isWaiting1 = false;

float currentPos2 = 90, targetPos2 = 90;
unsigned long lastMoveTime2 = 0, waitStartTime2 = 0, waitDuration2 = 0;
bool isWaiting2 = false;

void setNextTarget1() {
  targetPos1 = random(minLimit, maxLimit + 1);
  waitDuration1 = random(200, 800);
  isWaiting1 = false;
}

void setNextTarget2() {
  targetPos2 = random(minLimit, maxLimit + 1);
  waitDuration2 = random(200, 800);
  isWaiting2 = false;
}

// שליחת הדף בחלקים כדי למנוע קריסה של השרת
void handleRoot() {
  server.sendContent(F("<!DOCTYPE html><html><head><meta name='viewport' content='width=device-width, initial-scale=1.0'>"));
  server.sendContent(F("<style>body{font-family:sans-serif; text-align:center; background:#111; color:#eee; padding:10px;}"));
  server.sendContent(F(".btn{padding:20px; width:45%; margin:5px; border-radius:10px; border:none; font-weight:bold; font-size:18px; color:#fff;}"));
  server.sendContent(F(".on{background:#2ecc71;} .off{background:#e74c3c;}"));
  server.sendContent(F("input{width:90%; height:40px; margin:20px 0;}</style></head><body>"));
  
  server.sendContent(F("<h1>Ratatuille</h1>"));
  server.sendContent(F("<button class='btn on' onclick=\"fetch('/start')\">START</button>"));
  server.sendContent(F("<button class='btn off' onclick=\"fetch('/stop')\">STOP</button>"));
  
  String sliders = "<div><p>Speed: <span id='s'>" + String(speedFactor) + "</span>%</p>";
  sliders += "<input type='range' min='10' max='100' value='" + String(speedFactor) + "' onchange=\"fetch('/speed?val='+this.value);document.getElementById('s').innerText=this.value\"></div>";
  server.sendContent(sliders);
  
  server.sendContent(F("</body></html>"));
}

void setup() {
  // סריאל לדיבוג ראשוני בלבד
  Serial.begin(115200);
  delay(1000);

  ESP32PWM::allocateTimer(0);
  ESP32PWM::allocateTimer(1);
  servo1.attach(servo1Pin, 500, 2400);
  servo2.attach(servo2Pin, 500, 2400);

  // אתחול WiFi
  WiFi.mode(WIFI_AP);
  WiFi.softAP(ssid, password);
  
  // סגירת סריאל לשחרור פין D1
  Serial.flush();
  Serial.end();

  // הגדרת נתיבים
  server.on("/", HTTP_GET, handleRoot);
  server.on("/start", []() { isRunning = true; server.send(200, "text/plain", "OK"); });
  server.on("/stop", []() { isRunning = false; server.send(200, "text/plain", "OK"); });
  server.on("/speed", []() { speedFactor = server.arg("val").toInt(); server.send(200, "text/plain", "OK"); });

  server.begin();
  setNextTarget1();
  setNextTarget2();
}

void loop() {
  server.handleClient();

  if (isRunning) {
    unsigned long now = millis();
    int moveDelay = map(speedFactor, 10, 100, 45, 2);

    // תנועה זרוע 1
    if (isWaiting1) {
      if (now - waitStartTime1 >= waitDuration1) setNextTarget1();
    } else if (now - lastMoveTime1 > moveDelay) {
      lastMoveTime1 = now;
      if (currentPos1 < targetPos1) currentPos1 += 0.5; // תנועה חלקה יותר
      else if (currentPos1 > targetPos1) currentPos1 -= 0.5;
      servo1.write((int)currentPos1);
      if (abs(currentPos1 - targetPos1) < 0.6) { isWaiting1 = true; waitStartTime1 = now; }
    }

    // תנועה זרוע 2
    if (isWaiting2) {
      if (now - waitStartTime2 >= waitDuration2) setNextTarget2();
    } else if (now - lastMoveTime2 > moveDelay) {
      lastMoveTime2 = now;
      if (currentPos2 < targetPos2) currentPos2 += 0.5;
      else if (currentPos2 > targetPos2) currentPos2 -= 0.5;
      servo2.write((int)currentPos2);
      if (abs(currentPos2 - targetPos2) < 0.6) { isWaiting2 = true; waitStartTime2 = now; }
    }
  }
}