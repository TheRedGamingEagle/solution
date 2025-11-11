#include <WiFi.h>
#include "time.h"

#define BUZZER_PIN 25
#define BUZZER_DURATION 5000 

// WiFi hotspot
const char* ssid = "esp-alarm";
const char* password = "12346578";

// NTP settings
const char* ntpServer = "pool.ntp.org";
const long gmtOffset_sec = 0 * 3600;   
const int daylightOffset_sec = 0;

// Alarm time
int alarmHour = 4;
int alarmMinute = 46;

void connectWiFi() {
  Serial.printf("Connecting to WiFi: %s\n", ssid);
  WiFi.begin(ssid, password);
  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < 15000) {
    delay(500);
    Serial.print(".");
  }
  if (WiFi.status() == WL_CONNECTED) {
    Serial.printf("\nConnected! IP: %s\n", WiFi.localIP().toString().c_str());
  } else {
    Serial.println("\nFailed to connect to WiFi!");
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);

  connectWiFi();

  if (WiFi.status() == WL_CONNECTED) {
    configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);
    Serial.println("Waiting for NTP time...");
    struct tm timeinfo;
    while (!getLocalTime(&timeinfo)) {
      delay(500);
      Serial.print(".");
    }
    Serial.println("\nTime synchronized via NTP!");
  }

  Serial.printf("Alarm set for %02d:%02d\n", alarmHour, alarmMinute);
  Serial.println("You can set a new alarm via Serial in format: H M (e.g., 7 45)");
}

void loop() {
  struct tm timeinfo;
  if (getLocalTime(&timeinfo)) {
    int h = timeinfo.tm_hour;
    int m = timeinfo.tm_min;
    int s = timeinfo.tm_sec;

    // Print time every 5 seconds
    static unsigned long lastPrint = 0;
    if (millis() - lastPrint > 5000) {
      Serial.printf("Time: %02d:%02d:%02d\n", h, m, s);
      lastPrint = millis();
    }

    // Check alarm
    if (h == alarmHour && m == alarmMinute && s == 0) {
      Serial.println("⏰ Alarm triggered! Buzzer ON");
      digitalWrite(BUZZER_PIN, HIGH);
      delay(BUZZER_DURATION);
      digitalWrite(BUZZER_PIN, LOW);
      Serial.println("Buzzer OFF");
      delay(60000); // avoid retrigger within same minute
    }
  }

  // Check Serial input to set alarm
  if (Serial.available() >= 3) {
    int newH = Serial.parseInt();
    int newM = Serial.parseInt();
    if (newH >= 0 && newH <= 23 && newM >= 0 && newM <= 59) {
      alarmHour = newH;
      alarmMinute = newM;
      Serial.printf("✅ Alarm updated to %02d:%02d\n", alarmHour, alarmMinute);
    } else {
      Serial.println("❌ Invalid time. Use H (0-23) M (0-59)");
    }
    Serial.read(); // consume newline
  }

  delay(200);
}
