#include "rpcWiFi.h"
#include <PubSubClient.h>
#include <TFT_eSPI.h>
#include <SPI.h>
#include <DHT.h>
#include <Adafruit_Sensor.h>
#include "Air_Quality_Sensor.h"
#include "FreeRTOS.h"

AirQualitySensor sensor(A0);

const char *ssid = SSID;
const char *password = PASSWORD;

const char *mqtt_server = IP_SERVER;
const int mqtt_port = 1883;
const char *mqtt_sub_butt = "button";
const char *mqtt_pub_temp = "temp";
const char *mqtt_pub_humi = "humi";
const char *mqtt_pub_air = "air";
const char *mqtt_pub_msg = "msg";

#define DHTPIN D2
#define DHTTYPE DHT22

float temp;
float humi;
float airquality;

unsigned long previousMillis = 0;
const long interval = 5000;

DHT dht(DHTPIN, DHTTYPE);
WiFiClient wifiClient;
PubSubClient client(wifiClient);
TFT_eSPI tft = TFT_eSPI();

void callback(char *topic, byte *payload, unsigned int length)
{
  // Functie voor MQTT callback
}

void showDashboard()
{
  tft.fillScreen(TFT_BLACK);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);

  // Titel
  tft.setTextSize(2);
  tft.setCursor(100, 10);
  tft.println("DASHBOARD");
  tft.drawLine(20, 30, 300, 30, TFT_BLUE);

  // Temperatuur sectie
  tft.setTextSize(2);
  tft.setCursor(20, 50);
  tft.setTextColor(TFT_RED, TFT_BLACK);
  tft.print("Temp: ");
  tft.print(temp, 1);
  tft.println(" C");

  // Luchtvochtigheid sectie
  tft.setCursor(20, 90);
  tft.setTextColor(TFT_CYAN, TFT_BLACK);
  tft.print("Humidity: ");
  tft.print(humi, 1);
  tft.println(" %");

  // Luchtkwaliteit sectie
  tft.setCursor(20, 130);
  tft.setTextColor(TFT_GREEN, TFT_BLACK);
  tft.print("Air Quality: ");
  tft.print(airquality, 0);
  tft.println(" ppm");

  // Onderste lijn voor design
  tft.drawLine(20, 170, 300, 170, TFT_BLUE);

  // Status tekst
  tft.setTextSize(1);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.setCursor(20, 180);
  tft.println("Press joystick for emergency");
}

void reconnect()
{
  tft.fillScreen(TFT_BLACK);
  tft.setTextColor(TFT_WHITE);
  tft.setTextSize(2);
  tft.setCursor(20, 20);
  tft.println("Verbinden met MQTT...");

  while (!client.connected())
  {
    if (client.connect("Wio-Terminal-Client"))
    {
      client.subscribe(mqtt_sub_butt);
      tft.setCursor(20, 50);
      tft.println("MQTT verbonden!");
    }
    else
    {
      tft.setCursor(20, 50);
      tft.println("MQTT verbinding mislukt");
      tft.setCursor(20, 80);
      tft.println("Opnieuw proberen...");
      delay(5000);
      tft.fillRect(20, 50, 280, 60, TFT_BLACK);
    }
  }
}

void showEmergencyScreen()
{
  tft.fillScreen(TFT_RED);
  tft.setTextColor(TFT_WHITE, TFT_RED);
  tft.setTextSize(3);
  tft.setCursor(40, 60);
  tft.println("EMERGENCY!");
  for (int radius = 50; radius <= 90; radius += 20)
  {
    tft.drawCircle(160, 120, radius, TFT_WHITE);
  }
}

void sendMessage(const char *topic, const char *message)
{
  client.publish(topic, message);
}

void waitForButtonA()
{
  tft.setTextSize(2);
  tft.setCursor(30, 160);
  tft.println("Druk A om te sluiten");

  while (digitalRead(WIO_KEY_A) == HIGH)
  {
    delay(10);
  }

  sendMessage(mqtt_sub_butt, "All is OK");
  showDashboard(); // Update: showMainScreen vervangen door showDashboard
}

void airequality()
{
  int quality = sensor.slope();
  airquality = sensor.getValue();
  sendMessage(mqtt_pub_air, String(airquality).c_str());
}

void setup()
{
  dht.begin();

  tft.begin();
  tft.setRotation(1);
  tft.fillScreen(TFT_BLACK);
  tft.setTextColor(TFT_WHITE);
  tft.setTextSize(2);

  pinMode(WIO_5S_PRESS, INPUT_PULLUP);
  pinMode(WIO_KEY_A, INPUT_PULLUP);

  tft.setCursor(20, 20);
  tft.println("Verbinden met WiFi...");

  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED)
  {
    delay(1000);
    tft.print(".");
  }

  tft.setCursor(20, 50);
  tft.println("WiFi verbonden!");

  client.setServer(mqtt_server, mqtt_port);
  client.setCallback(callback);

  if (!client.connected())
  {
    reconnect();
  }

  tft.setCursor(20, 80);
  tft.println("Sensor initialiseren...");

  if (sensor.init())
  {
    tft.setCursor(20, 110);
    tft.println("Sensor gereed");
  }
  else
  {
    tft.setCursor(20, 110);
    tft.println("Sensor FOUT!");
  }

  delay(2000);
  showDashboard(); // Update: showMainScreen vervangen door showDashboard
}

void loop()
{
  unsigned long currentMillis = millis();
  temp = dht.readTemperature();
  humi = dht.readHumidity();

  if (!client.connected())
  {
    reconnect();
    showDashboard(); // Update: showMainScreen vervangen door showDashboard
  }
  client.loop();

  if (digitalRead(WIO_5S_PRESS) == LOW)
  {
    showEmergencyScreen();
    sendMessage(mqtt_sub_butt, "Emergency Button Pressed! PANIEEEEKKKKK!!!!!");
    waitForButtonA();
  }

  if (currentMillis - previousMillis >= interval)
  {
    previousMillis = currentMillis;
    sendMessage(mqtt_pub_temp, String(temp).c_str());
    sendMessage(mqtt_pub_humi, String(humi).c_str());
    sendMessage(mqtt_pub_msg, "test");
    airequality();
    showDashboard(); // Update het dashboard elke 5 seconden
  }
}
