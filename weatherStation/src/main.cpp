#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <String.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <time.h>

const char* ssid = "TONG_WIFI@2.4G";
const char* password = "063352397TONG";
const char* ntpServer = "pool.ntp.org";
const long gmtOffset_sec = 8 * 3600; // GMT+8
const int daylightOffset_sec = 0;

long previousMillis = 0;
const long interval = 6000; // 1 minute
int offset = 30;

float temperature;
float feelsLike;
int humidity;
int weatherCode;
float windSpeed;
const char* daysoftheweek[] = {"SUN", "MON", "TUE", "WED", "THU", "FRI", "SAT"};

const int nextButton = 18;
const int confirmButton = 19;
unsigned long debounce1 = 0;
unsigned long debounce2 = 0;
int buttonState1 = 1;
int buttonState2 = 1;
int lastButtonState1 = 1;
int lastButtonState2 = 1;

int alarmHour = 0;
int alarmMin = 0;
bool alarmSet = false;
bool alarmRinging = false;
static unsigned long lastClockUpdate = 0;

const int ledPin =2;
int ledState = LOW;
unsigned long previousMillis_2 =0;
const long interval_2 = 200;

const char* serverName = "https://api.open-meteo.com/v1/forecast?latitude=2.196&longitude=102.2405&current=temperature_2m,relative_humidity_2m,apparent_temperature,weather_code,wind_speed_10m&timezone=Asia/Kuala_Lumpur";
String jsonData;

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

enum State {
  State_Time ,
  State_Weather,
  State_Detail,
  State_SetHour,
  State_SetMin,
  State_Confirm,
  State_AlarmRinging
};

// Use the enum type for the state variable
State currentState = State_Time;

void initWIFI();
void fetchWeatherData();
void drawScreen(State currentState,int offset);
void scrollAnimation(State fromPage, State toPage);
void confirmPressHandler();
void nextPressHandler();
void blinking_led();

String getWeatherDescription(int code) {
  switch (code) {
    case 0: return "Clear Sky";
    case 1: return "Mainly Clear";
    case 2: return "Partly Cloudy";
    case 3: return "Overcast";
    case 45: return "Foggy";
    case 48: return "Foggy";
    case 51: return "Drizzle";
    case 53: return "Drizzle";
    case 55: return "Drizzle";
    case 61: return "Rain";
    case 63: return "Rain";
    case 65: return "Rain";
    case 75: return "Snow";
    case 80: return "Showers";
    case 81: return "Showers";
    case 82: return "Showers";
    case 95: return "Thunderstorm";
    case 96: return "Thunderstorm";
    case 99: return "Thunderstorm";
    default: return "Unknown";
  }
}

// 16x16 Sun Icon
const unsigned char icon_sun[] PROGMEM = {
  0x01, 0x80, 0x01, 0x80, 0x08, 0x10, 0x0c, 0x30, 0x03, 0xc0, 0x34, 0x2c, 0x48, 0x12, 0x50, 0x0a, 
  0x50, 0x0a, 0x48, 0x12, 0x34, 0x2c, 0x03, 0xc0, 0x0c, 0x30, 0x08, 0x10, 0x01, 0x80, 0x01, 0x80
};

// 16x16 Cloud Icon
const unsigned char icon_cloud[] PROGMEM = {
  0x00, 0x00, 0x00, 0x00, 0x01, 0x80, 0x03, 0xc0, 0x07, 0xe0, 0x1f, 0xf0, 0x3f, 0xf8, 0x7f, 0xfc, 
  0x7f, 0xfc, 0x7f, 0xfc, 0x3f, 0xf8, 0x1f, 0xf0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
};

// 16x16 Rain Icon
const unsigned char icon_rain[] PROGMEM = {
  0x01, 0x80, 0x03, 0xc0, 0x07, 0xe0, 0x1f, 0xf0, 0x3f, 0xf8, 0x7f, 0xfc, 0x7f, 0xfc, 0x3f, 0xf8, 
  0x08, 0x20, 0x08, 0x20, 0x04, 0x10, 0x04, 0x10, 0x02, 0x08, 0x02, 0x08, 0x01, 0x04, 0x00, 0x00
};

//16x16 thunderstorm icon
const unsigned char icon_storm[] PROGMEM = {
  0x01, 0x80, 0x03, 0xc0, 0x07, 0xe0, 0x1f, 0xf0, 0x3f, 0xf8, 0x7f, 0xfc, 0x7f, 0xfc, 0x3f, 0xf8, 
  0x00, 0xc0, 0x01, 0x80, 0x03, 0xc0, 0x00, 0x80, 0x01, 0x00, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00
};

// 8x8 Thermometer Icon
const unsigned char icon_temp_8x8[] PROGMEM = {
  0x18, 0x24, 0x24, 0x24, 0x5a, 0x99, 0x99, 0x7e
};

// 8x8 Humidity (Water Drop) Icon
const unsigned char icon_drop_8x8[] PROGMEM = {
  0x18, 0x18, 0x3c, 0x3c, 0x7e, 0xff, 0xff, 0x7e
};

// 8x8 Cloud Icon
const unsigned char icon_cloud_8x8[] PROGMEM = {
  0x00, 0x38, 0x7C, 0xFE, 0xFF, 0x7E, 0x00, 0x00
};

// 8x8 Wind Icon
const unsigned char icon_wind_8x8[] PROGMEM = {
  0x00, 0x3c, 0x42, 0x00, 0x7e, 0x81, 0x00, 0x3c
};

void setup() {
  Serial.begin(115200);
  pinMode(ledPin,OUTPUT);
  pinMode(nextButton,INPUT_PULLUP);
  pinMode(confirmButton,INPUT_PULLUP);
  if(!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println(F("SSD1306 allocation failed"));
    for(;;);
  }
  display.clearDisplay();
  initWIFI();
  configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);
  display.clearDisplay();
  Serial.println("fetching weather data...");
  fetchWeatherData();
  drawScreen(currentState,0);
}

void loop() {
  if (currentState == State_AlarmRinging) {
    blinking_led(); 
  } else {
    digitalWrite(ledPin, LOW);
    ledState = LOW;
  }
  unsigned long currentMillis = millis();
  if (currentMillis - previousMillis >= interval) {
    previousMillis = currentMillis;
    fetchWeatherData();
  }

  if (currentMillis - lastClockUpdate >= 1000) {
    lastClockUpdate = currentMillis;
    struct tm timeinfo;
    if (getLocalTime(&timeinfo)) {
      drawScreen(currentState,0);
      if (alarmSet && !alarmRinging && timeinfo.tm_hour == alarmHour && timeinfo.tm_min == alarmMin && timeinfo.tm_sec == 0) {
        alarmRinging = true;
        currentState = State_AlarmRinging;
      }
    }
  }

  int reading1 = digitalRead(nextButton);
  if (reading1 != lastButtonState1) {//if button is pressed
    debounce1 = millis();// reset the debouncing timer, start counting
  }

  if ((millis() - debounce1) > 50) {//after 100ms
    if (reading1 != buttonState1) {//still press
      buttonState1 = reading1;//valid the reading
      if (buttonState1 == LOW) {
        nextPressHandler();
        drawScreen(currentState,0);
      }
    }
  }
  lastButtonState1 = reading1;

  int reading2 = digitalRead(confirmButton);
  if (reading2 != lastButtonState2) {//if button is pressed
    debounce2 = millis();// reset the debouncing timer, start counting
  }

  if ((millis() - debounce2) > 50) {//after 100ms
    if (reading2 != buttonState2) {//still press
      buttonState2 = reading2;//valid the reading
      if (buttonState2 == LOW) {
        confirmPressHandler();
        drawScreen(currentState,0);
      }
    }
  }
  lastButtonState2 = reading2;
}


void initWIFI() { 
  WiFi.begin(ssid, password);
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0,0);
  display.println("Connecting to WiFi...");

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    display.print(".");
    display.display();
  }
  display.clearDisplay();
  display.setCursor(0,0);
  display.println("WiFi Connected!");
  display.println("IP: " + WiFi.localIP().toString());
  display.display();
  delay(2000);
}

void fetchWeatherData() { 
  if (WiFi.status() == WL_CONNECTED) {
    WiFiClientSecure client;
    HTTPClient http;
    client.setInsecure();

    http.begin(client, serverName);
    int httpResponseCode = http.GET();
    
    if (httpResponseCode > 0) {
      jsonData = http.getString();
      JsonDocument doc; 
      deserializeJson(doc, jsonData);

      temperature = doc["current"]["temperature_2m"];
      humidity = doc["current"]["relative_humidity_2m"];
      feelsLike = doc["current"]["apparent_temperature"];
      weatherCode = doc["current"]["weather_code"];
      windSpeed = doc["current"]["wind_speed_10m"];
    } else {
      Serial.print("Error code: ");
      Serial.println(httpResponseCode);
    }
    http.end();
  } else {
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(0,0);
    display.println("WiFi Disconnected");
    display.display();
  }
}

void drawScreen(State currentState,int offset) {
  switch(currentState) {
    case State_Time:
      display.clearDisplay();
      struct tm timeinfo;
      if(!getLocalTime(&timeinfo)) {
        display.setCursor(0,0);
        display.println("Failed to get time");
        display.display();
        return;
      }
      display.setTextSize(1);
      display.setCursor(30, 0+offset);
      display.println(String(timeinfo.tm_mday) + "-" + String(timeinfo.tm_mon + 1) + "-" + String(timeinfo.tm_year + 1900) + " " + daysoftheweek[timeinfo.tm_wday]);
      display.setTextSize(3);
      if(timeinfo.tm_min < 10) {
        display.setCursor(20, 18+offset);
        display.println(String(timeinfo.tm_hour) + ":0" + String(timeinfo.tm_min));
      } else {
        display.setCursor(20, 18+offset);
        display.println(String(timeinfo.tm_hour) + ":" + String(timeinfo.tm_min));
      }
      if(alarmSet==true){
        display.setTextSize(1);
        display.setCursor(15,50+offset);
        display.printf("alarm set: %02d:%02d\n", alarmHour, alarmMin);
      }
      display.display(); 
      break;

    case State_Weather:
      display.clearDisplay();
      display.setTextSize(1);
      display.setTextColor(SSD1306_WHITE);
      display.setCursor(0, 0+offset);
      display.println("Melaka, MY");
      display.setTextSize(2);
      display.setCursor(15, 20+offset);
      display.println(String(temperature, 1) + ((char)247) + "C");
      if (weatherCode == 0 || weatherCode == 1) {
        display.drawBitmap(100, 20 + offset, icon_sun, 16, 16, SSD1306_WHITE);
      } else if (weatherCode == 2 || weatherCode == 3) {
        display.drawBitmap(100, 20 + offset, icon_cloud, 16, 16, SSD1306_WHITE);
      } else if ((weatherCode >= 51 && weatherCode <= 67) || (weatherCode >= 80 && weatherCode <= 82)) {
        display.drawBitmap(100, 20 + offset, icon_rain, 16, 16, SSD1306_WHITE);
      } else if (weatherCode >= 95 && weatherCode <= 99) {
        display.drawBitmap(100, 20 + offset, icon_storm, 16, 16, SSD1306_WHITE); 
      }
      display.setTextSize(1);
      display.setCursor(0,50+offset);
      display.println("Feels Like: " + String(feelsLike, 1) + ((char)247) + "C");
      display.display();
      break;
    
    case State_Detail:
      display.clearDisplay();
      display.setTextSize(1);
      display.setTextColor(SSD1306_WHITE);
      display.drawBitmap(0, 0+ offset, icon_temp_8x8, 8, 8, SSD1306_WHITE);
      display.setCursor(10, 0+offset);
      display.println("Feels Like: " + String(feelsLike, 1) + ((char)247) + "C");
      display.drawBitmap(0, 14+ offset, icon_drop_8x8, 8, 8, SSD1306_WHITE);
      display.setCursor(10, 14+offset);
      display.println("Humidity: " + String(humidity) + "%");
      display.drawBitmap(0, 28+ offset, icon_cloud_8x8, 8, 8, SSD1306_WHITE);
      display.setCursor(10, 28+offset);
      display.println("Weather: " + getWeatherDescription(weatherCode));
      display.drawBitmap(0, 42+ offset, icon_wind_8x8, 8, 8, SSD1306_WHITE);
      display.setCursor(10, 42+offset);
      display.println("Wind Speed:" + String(windSpeed, 1) + "km/h");
      display.display();
      break;
    case State_SetHour:
      display.clearDisplay();
      display.setTextSize(1);
      display.setTextColor(SSD1306_WHITE);
      display.setCursor(0,0);
      display.println("Alarm Setting Mode");
      display.setCursor(0,10);
      display.println("next: +1,con: confirm");
      display.setTextSize(2);
      display.setCursor(10, 25+offset);
      display.printf("[%02d]:%02d\n", alarmHour, alarmMin);
      display.display();
      break;
    case State_SetMin:
      display.clearDisplay();
      display.setTextSize(1);
      display.setTextColor(SSD1306_WHITE);
      display.setCursor(0,0);
      display.println("Alarm Setting Mode");
      display.setCursor(0, 10);
      display.println("next: +1,con: confirm");
      display.setTextSize(2);
      display.setCursor(10, 25+offset);
      display.printf("%02d:[%02d]\n", alarmHour, alarmMin);
      display.display();
      break;
    case State_Confirm:
      display.clearDisplay();
      display.setTextSize(1);
      display.setTextColor(SSD1306_WHITE);
      display.setCursor(0,0+offset);
      display.println("Confirm alarm set");
      display.setCursor(0,10+offset);
      display.println("next: cancel");
      display.setCursor(0,20+offset);
      display.println("con: confirm");
      display.display();
      break;
    case State_AlarmRinging:
      display.clearDisplay();
      display.setTextSize(2);
      display.setTextColor(SSD1306_WHITE);
      display.setCursor(0,0+offset);
      display.printf("Its %02d:%02d!\n", alarmHour, alarmMin);
      display.setTextSize(1);
      display.setCursor(0,30+offset);
      display.println("Press any to disable alarm");
      display.display();
      break;
  }
}

void scrollAnimation(State fromPage, State toPage){
  int speed =10;
  for (int i = 0; i< SCREEN_HEIGHT;i+=speed){
    display.clearDisplay();
    drawScreen(fromPage,-i);
    drawScreen(toPage,SCREEN_HEIGHT-i);
    display.display();
  }
}

void nextPressHandler(){
  State previousState = currentState;
  switch (currentState){
    case State_Time:
      currentState= State_Weather;
      break;
    case State_Weather:
      currentState=State_Detail;
      break;
    case State_Detail:
      currentState=State_Time;
      break;
    case State_SetHour:
      alarmHour = (alarmHour +1) %24;
      break;
    case State_SetMin:
      alarmMin = (alarmMin + 1) %60;
      break;
    case State_Confirm:
      alarmSet = false;
      currentState = State_Time;
      break;
    case State_AlarmRinging:
      alarmRinging = false;
      currentState = State_Time;
      break;
  } 
  scrollAnimation(previousState,currentState);
}

void confirmPressHandler(){
  switch (currentState){
    case State_Time:
      currentState= State_SetHour;
      break;
    case State_Weather:
      currentState=State_SetHour;
      break;
    case State_Detail:
      currentState=State_SetHour;
      break;
    case State_SetHour:
      currentState=State_SetMin;
      break;
    case State_SetMin:
      currentState=State_Confirm;
      break;
    case State_Confirm:
      alarmSet = true;
      currentState = State_Time;
      break;
    case State_AlarmRinging:
      break;
  }
}

void blinking_led(){
  unsigned long currentMillis_2 = millis();

  if(currentMillis_2 - previousMillis_2 >= interval_2){
    previousMillis_2 = currentMillis_2;
    if(ledState == LOW){
      ledState = HIGH;
    }else{
      ledState = LOW;
    }
    digitalWrite(ledPin , ledState);

  }
}