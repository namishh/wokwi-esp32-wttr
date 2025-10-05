#include <LiquidCrystal.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>

LiquidCrystal lcd(12, 13, 14, 27, 26, 25); 

const char* WIFI_SSID = "Wokwi-GUEST";
const char* WIFI_PASS = "";
const char* WEATHER_URL = "https://wttr.in/<CityName>?format=%22%l:+%C+%t%22";

String weather = "<CityName>: Partly cloudy +33°C";
int weatherLen = 0;
String weatherDisplay = "";
unsigned long lastFetchMs = 0;
const unsigned long REFRESH_INTERVAL_MS = 10UL * 60UL * 1000UL;

String stripDegreeSimple(const String &input) {
  size_t n = input.length();
  if (n == 0) return "C";

  if (n >= 1 && (input[n - 1] == 'C')) {
    n -= 1;
  }

  while (n > 0 && input[n - 1] == ' ') {
    n -= 1;
  }

  if (n >= 2 && (unsigned char)input[n - 2] == 0xC2 && (unsigned char)input[n - 1] == 0xB0) {
    n -= 2;
  } else if (n >= 1 && (unsigned char)input[n - 1] == 0xB0) {
    n -= 1;
  }

  while (n > 0 && input[n - 1] == ' ') {
    n -= 1;
  }

  return input.substring(0, n) + " C";
}

String sanitizeWeather(const String &raw) {
  String s = raw;
  s.trim();
  if (s.length() >= 2 && s[0] == '"' && s[s.length() - 1] == '"') {
    s = s.substring(1, s.length() - 1);
  }
  return s;
}

void connectWiFi() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < 15000) {
    delay(250);
  }
}

String httpGet(const char* url) {
  WiFiClientSecure client;
  client.setInsecure();
  HTTPClient http;
  if (!http.begin(client, url)) {
    return String("");
  }
  int code = http.GET();
  String body = "";
  if (code == 200) {
    body = http.getString();
  }
  http.end();
  return body;
}

void setup() {
  lcd.begin(16, 2);
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Fetching Weather....");
  connectWiFi();

  String fetched = httpGet(WEATHER_URL);
  if (fetched.length() > 0) {
    weather = fetched;
  }

  weatherDisplay = stripDegreeSimple(sanitizeWeather(weather));
  weatherLen = weatherDisplay.length();
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print(weatherDisplay);
  lastFetchMs = millis();
}

void loop() {
  static unsigned long lastScrollMs = 0;
  static int scrolledSteps = 0;

  if (millis() - lastFetchMs >= REFRESH_INTERVAL_MS) {
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Fetching Weather");
    connectWiFi();
    String fetched = httpGet(WEATHER_URL);
    if (fetched.length() > 0) {
      weather = fetched;
      weatherDisplay = stripDegreeSimple(sanitizeWeather(weather));
      weatherLen = weatherDisplay.length();
    }
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print(weatherDisplay);
    scrolledSteps = 0;
    lastFetchMs = millis();
  }

  unsigned long now = millis();
  if (now - lastScrollMs >= 250) {
    lastScrollMs = now;
    if (scrolledSteps < weatherLen) {
      lcd.scrollDisplayLeft();
      scrolledSteps++;
    } else {
      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print(weatherDisplay);
      scrolledSteps = 0;
    }
  }
}
