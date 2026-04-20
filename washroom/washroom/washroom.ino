/************************************************************
 SMART WASHROOM HYGIENE MAINTAINER
 FINAL VERSION WITH:
 ✔ DHT11 Temperature + Humidity
 ✔ MQ Gas Sensor
 ✔ OLED Display
 ✔ Blynk IoT Dashboard
 ✔ Green / Red LED
 ✔ Buzzer Alert
 ✔ Single IR Person Count
 ✔ After 5 People = Cleaning Required
 ✔ Cleaner Reset Button from Blynk

 ---------------- BLYNK PINS ----------------
 V0 = Temperature
 V1 = Humidity
 V2 = Gas Value
 V3 = Status Text
 V4 = Alert Count
 V5 = People Used Count
 V6 = Usage Alert LED
 V7 = Reset Button (Push)
************************************************************/

#define BLYNK_TEMPLATE_ID "TMPL3wY_AYswg"
#define BLYNK_TEMPLATE_NAME "Smart Washroom Hygene Maintainer"
#define BLYNK_AUTH_TOKEN "bVLXxHJBZysK81ohm1b38ucg9MTAHK7E"

#define BLYNK_PRINT Serial

#include <ESP8266WiFi.h>
#include <BlynkSimpleEsp8266.h>
#include <DHT.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

//---------------- WIFI ----------------
char ssid[] = "Hello";
char pass[] = "123456789";

//---------------- DHT11 ----------------
#define DHTPIN D4
#define DHTTYPE DHT11
DHT dht(DHTPIN, DHTTYPE);

//---------------- MQ SENSOR ------------
#define MQ_PIN A0

//---------------- OLED -----------------
Adafruit_SSD1306 display(128, 32, &Wire);

//---------------- OUTPUTS --------------
#define GREEN_LED D0
#define RED_LED   D3
#define BUZZER    1

//---------------- IR SENSOR ------------
#define IR_PIN D5

BlynkTimer timer;

//---------------- VARIABLES ------------
int alertCount = 0;
bool lastAlert = false;

int peopleCount = 0;
bool waitingExit = false;
bool lastIRState = HIGH;

//==================================================

void oledShow(String a, String b, String c)
{
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  display.setCursor(0,0);
  display.println(a);

  display.setCursor(0,10);
  display.println(b);

  display.setCursor(0,22);
  display.println(c);

  display.display();
}

//==================================================

void beepAlert()
{
  digitalWrite(BUZZER, HIGH);
  delay(300);
  digitalWrite(BUZZER, LOW);
}

//==================================================
// BLYNK RESET BUTTON (V7)
BLYNK_WRITE(V7)
{
  int value = param.asInt();

  if (value == 1)
  {
    peopleCount = 0;
    waitingExit = false;

    Blynk.virtualWrite(V5, peopleCount);
    Blynk.virtualWrite(V6, 0);

    oledShow("SYSTEM RESET", "Cleaned", "");

    Serial.println("Usage Counter Reset");
  }
}

//==================================================
// SINGLE IR PERSON COUNT
void checkIRUsage()
{
  bool irState = digitalRead(IR_PIN);

  if (lastIRState == HIGH && irState == LOW)
  {
    delay(150);

    if (!waitingExit)
    {
      waitingExit = true;
      Serial.println("Person Entered");
    }
    else
    {
      waitingExit = false;
      peopleCount++;

      Serial.print("Used Count: ");
      Serial.println(peopleCount);
    }
  }

  lastIRState = irState;
}

//==================================================

void sendData()
{
  float h = dht.readHumidity();
  float t = dht.readTemperature();

  int gas = 0;

  for (int i = 0; i < 10; i++)
  {
    gas += analogRead(MQ_PIN);
    delay(5);
  }

  gas = gas / 10;

  if (isnan(h) || isnan(t)) return;

  String statusText = "CLEAN";
  bool alertNow = false;

  //---------------- SENSOR LOGIC ----------------
  if (gas > 980 || h > 88)
  {
    statusText = "NEED CLEANING";
    alertNow = true;
  }
  else if (gas > 900 || h > 75)
  {
    statusText = "MODERATE";
  }
  else
  {
    statusText = "CLEAN";
  }

  //---------------- USAGE LOGIC ----------------
  if (peopleCount >= 5)
  {
    statusText = "NEED CLEANING";
    alertNow = true;
  }

  //---------------- OUTPUTS ----------------
  if (alertNow)
  {
    digitalWrite(GREEN_LED, LOW);
    digitalWrite(RED_LED, HIGH);

    if (!lastAlert)
    {
      alertCount++;
      beepAlert();
    }
  }
  else
  {
    digitalWrite(GREEN_LED, HIGH);
    digitalWrite(RED_LED, LOW);
  }

  lastAlert = alertNow;

  //---------------- OLED ----------------
  oledShow(
    "WASHROOM STATUS",
    statusText,
    "Used:" + String(peopleCount)
  );

  //---------------- BLYNK ----------------
  Blynk.virtualWrite(V0, t);
  Blynk.virtualWrite(V1, h);
  Blynk.virtualWrite(V2, gas);
  Blynk.virtualWrite(V3, statusText);
  Blynk.virtualWrite(V4, alertCount);
  Blynk.virtualWrite(V5, peopleCount);
  Blynk.virtualWrite(V6, peopleCount >= 5 ? 1 : 0);

  //---------------- SERIAL ----------------
  Serial.print("Temp:");
  Serial.print(t);

  Serial.print(" Hum:");
  Serial.print(h);

  Serial.print(" Gas:");
  Serial.print(gas);

  Serial.print(" Used:");
  Serial.print(peopleCount);

  Serial.print(" Status:");
  Serial.println(statusText);
}

//==================================================

void setup()
{
  Serial.begin(9600);

  pinMode(GREEN_LED, OUTPUT);
  pinMode(RED_LED, OUTPUT);
  pinMode(BUZZER, OUTPUT);
  pinMode(IR_PIN, INPUT);

  digitalWrite(GREEN_LED, LOW);
  digitalWrite(RED_LED, LOW);
  digitalWrite(BUZZER, LOW);

  dht.begin();

  display.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  display.display();
  delay(1000);
  display.clearDisplay();
  display.display();

  oledShow("SMART WASHROOM", "Connecting...", "");

  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);

  oledShow("SYSTEM READY", "Monitoring...", "");

  timer.setInterval(2000L, sendData);
}

//==================================================

void loop()
{
  Blynk.run();
  timer.run();
  checkIRUsage();
}