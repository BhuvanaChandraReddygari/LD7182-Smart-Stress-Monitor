#include <WiFi.h>
#include <ThingSpeak.h>
#include <DHT.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "secrets.h"

#define DHT_PIN  4
#define HR_PIN   5
#define GSR_PIN  6
#define LED_LOW  15
#define LED_MED  16
#define LED_HIGH 17
#define DHT_TYPE DHT22

// Credentials loaded from secrets.h (not committed to GitHub)

DHT dht(DHT_PIN, DHT_TYPE);
Adafruit_SSD1306 display(128, 64, &Wire, -1);
WiFiClient client;

int classifyStress(float hr, float hrv, float temp, float gsr) {
  float hr_n   = (hr   - 55.0f) / 65.0f;
  float hrv_n  = (hrv  - 20.0f) / 80.0f;
  float temp_n = (temp - 35.0f) / 3.5f;
  float gsr_n  =  gsr            / 4095.0f;   // 12-bit ADC on ESP32-S3
  float score  = (hr_n * 0.35f) + ((1.0f - hrv_n) * 0.30f)
               + (temp_n * 0.20f) + (gsr_n * 0.15f);
  if      (score < 0.35f) return 0;
  else if (score < 0.65f) return 1;
  else                    return 2;
}

void connectWiFi() {
  display.clearDisplay();
  display.setCursor(0, 0);
  display.setTextSize(1);
  display.println("Connecting WiFi...");
  display.display();

  WiFi.begin(WIFI_SSID, WIFI_PASS);  // defined in secrets.h
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi connected: " + WiFi.localIP().toString());
  display.println("WiFi OK!");
  display.display();
  delay(1000);
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_LOW,  OUTPUT);
  pinMode(LED_MED,  OUTPUT);
  pinMode(LED_HIGH, OUTPUT);

  dht.begin();
  Wire.begin(8, 9);
  display.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  display.clearDisplay();
  display.setTextColor(WHITE);
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println("Smart Stress Monitor");
  display.println("  Booting...");
  display.display();
  delay(1000);

  connectWiFi();
  ThingSpeak.begin(client);
}

void loop() {
  // Read DHT22 temperature
  float temp = dht.readTemperature();
  if (isnan(temp)) temp = 36.5f;

  // Read potentiometers (simulate HR and GSR sensors in Wokwi)
  int hrRaw  = analogRead(HR_PIN);   // 0–4095
  int gsrRaw = analogRead(GSR_PIN);  // 0–4095

  float hr  = 55.0f + (hrRaw  / 4095.0f) * 65.0f;  // maps to 55–120 BPM
  float hrv = 80.0f - (hrRaw  / 4095.0f) * 60.0f;  // inverse: high HR = low HRV
  float gsr = (float)gsrRaw;

  int stress = classifyStress(hr, hrv, temp, gsr);
  const char* label = (stress == 0) ? "LOW" : (stress == 1) ? "MEDIUM" : "HIGH";

  // Drive indicator LEDs
  digitalWrite(LED_LOW,  stress == 0);
  digitalWrite(LED_MED,  stress == 1);
  digitalWrite(LED_HIGH, stress == 2);

  // Update OLED display
  display.clearDisplay();
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println("= STRESS MONITOR =");
  display.printf("HR:   %.1f BPM\n", hr);
  display.printf("HRV:  %.1f ms\n",  hrv);
  display.printf("Temp: %.1f C\n",   temp);
  display.printf("GSR:  %.0f\n",     gsr);
  display.println("------------------");
  display.setTextSize(2);
  display.println(label);
  display.display();

  Serial.printf("HR:%.1f HRV:%.1f Temp:%.1f GSR:%.0f -> %s\n",
                hr, hrv, temp, gsr, label);

  // Upload to ThingSpeak (fields 1-5)
  ThingSpeak.setField(1, hr);
  ThingSpeak.setField(2, hrv);
  ThingSpeak.setField(3, temp);
  ThingSpeak.setField(4, gsr);
  ThingSpeak.setField(5, (float)stress);

  int result = ThingSpeak.writeFields(TS_CHANNEL_ID, TS_WRITE_KEY);
  if (result == 200) {
    Serial.println("ThingSpeak: update OK");
  } else {
    Serial.printf("ThingSpeak: error %d\n", result);
  }

  delay(20000);  // ThingSpeak free tier requires >= 15 s between updates
}
