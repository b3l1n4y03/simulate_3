#include <Arduino.h>
#include <FastLED.h>
#include <WiFiNINA.h>     // Gebruik WiFiNINA voor Arduino Uno WiFi Rev2
#include <PubSubClient.h> // MQTT client bibliotheek

#define PIR_PIN 3  // PIR-sensor aangesloten op pin 3
#define LDR_PIN A0 // Licht sensor (LDR) aangesloten op analoge pin A0
#define LED_PIN 2  // WS2812B LED strip aangesloten op pin 2
#define NUM_LEDS 34 // Aantal LEDs in de strip

CRGB leds[NUM_LEDS]; // Array om de LEDs te beheren

const char *ssid = SSID;     // WiFi SSID
const char *password = PASSWORD; // WiFi wachtwoord

// MQTT gegevens
const char *mqtt_server = IP_SERVER;
const int mqtt_port = 1883;
const char *mqtt_topic = "Light";
const char *mqtt_topic2 = "Beweging";
const char *mqtt_topic3 = "accurrent";

WiFiClient wifiClient;
PubSubClient client(wifiClient);

int motionDetected = 0;   // Variabele voor beweging
int lightLevel = 0;       // Variabele voor lichtniveau
int lightThreshold = 800; // Drempelwaarde voor donker

const int ACPin = A2;     // AC-stroomsensor pin
#define ACTectionRange 20 // Stroomdetectiebereik
#define VREF 5.0          // Referentiespanning

float ACCurrentValue;

unsigned long lastReconnectAttempt = 0;

// Functie om WiFi te verbinden
void setup_wifi()
{
  Serial.print("Verbinden met WiFi: ");
  Serial.println(ssid);
  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED)
  {
    delay(1000);
    Serial.print(".");
  }
  Serial.println(" Verbonden!");
}

// Functie om MQTT te verbinden
void reconnect()
{
  if (!client.connected())
  {
    if (WiFi.status() != WL_CONNECTED)
    {
      setup_wifi();
    }
    if (client.connect("ArduinoClient"))
    {
      Serial.println("Verbonden met MQTT broker");
    }
    else
    {
      Serial.print("MQTT verbindingsfout: ");
      Serial.println(client.state());
    }
  }
}

// Functie om AC-stroom te lezen
float readACCurrentValue()
{
  float peakVoltage = 0;
  for (int i = 0; i < 5; i++)
  {
    peakVoltage += analogRead(ACPin);
    delay(1);
  }
  peakVoltage /= 5;
  float voltageVirtualValue = peakVoltage * 0.707;
  voltageVirtualValue = (voltageVirtualValue / 1024 * VREF) / 2;
  return voltageVirtualValue * ACTectionRange;
}

// Publiceer sensorgegevens naar MQTT
void publishSensorData()
{
  char light_payload[8];
  char motion_payload[8];
  char accurrent_payload[8];

  dtostrf(lightLevel, 1, 2, light_payload);
  dtostrf(motionDetected, 1, 2, motion_payload);
  dtostrf(ACCurrentValue, 1, 2, accurrent_payload);

  client.publish(mqtt_topic, light_payload);
  client.publish(mqtt_topic2, motion_payload);
  client.publish(mqtt_topic3, accurrent_payload);
}

// LED-strip aansturen
void controlLEDs()
{
  if (lightLevel < lightThreshold && motionDetected == HIGH)
  {
    fill_solid(leds, NUM_LEDS, CRGB::White);
  }
  else
  {
    FastLED.clear();
  }
  FastLED.show();
}

// Debug informatie printen
void printDebugInfo()
{
  Serial.print("Lichtniveau: ");
  Serial.print(lightLevel);
  Serial.print(" | Beweging: ");
  Serial.print(motionDetected);
  Serial.print(" | Stroom: ");
  Serial.println(ACCurrentValue);
}

void setup()
{
  pinMode(PIR_PIN, INPUT);
  FastLED.addLeds<WS2812, LED_PIN, GRB>(leds, NUM_LEDS);
  FastLED.clear();
  FastLED.show();

  Serial.begin(115200);
  setup_wifi();

  client.setServer(mqtt_server, mqtt_port);
}

void loop()
{
  if (!client.connected())
  {
    reconnect();
  }
  client.loop();

  ACCurrentValue = readACCurrentValue();
  motionDetected = digitalRead(PIR_PIN);
  lightLevel = analogRead(LDR_PIN);

  publishSensorData();
  controlLEDs();
  printDebugInfo();

  delay(1000);
}