#include <Arduino.h>

const int LDR_PIN = A0;    // Analoge pin waar de LDR op is aangesloten
const int LED_PIN = 8;     // Digitale pin waar de LED op is aangesloten
const int THRESHOLD = 500; // Drempelwaarde voor licht/donker (pas dit aan indien nodig)

void setup()
{
  Serial.begin(9600);       // Start seriële communicatie
  pinMode(LED_PIN, OUTPUT); // Stel de LED-pin in als uitgang
}

void loop()
{
  int ldrValue = analogRead(LDR_PIN); // Lees de waarde van de LDR

  Serial.print("LDR waarde: ");
  Serial.println(ldrValue); // Toon de LDR waarde in de seriële monitor

  // Controleer of het donker of licht is
  if (ldrValue < THRESHOLD)
  {
    digitalWrite(LED_PIN, HIGH); // Zet de LED aan als het donker is
    Serial.println("Het is donker, LED aan");
  }
  else
  {
    digitalWrite(LED_PIN, LOW); // Zet de LED uit als het licht is
    Serial.println("Het is licht, LED uit");
  }

  delay(500); // Wacht 1 seconde voor de volgende meting
}

// Arduino Sample Code
// www.DFRobot.com
// Last modified on 14th March 2012 by HJS
// This code has been updated to work with the sample code provided in the Wiki

// int Relay = 3;

// void setup()
// {
//   pinMode(13, OUTPUT);    // Set Pin13 as output
//   digitalWrite(13, HIGH); // Set Pin13 High
//   pinMode(Relay, OUTPUT); // Set Pin3 as output
// }
// void loop()
// {
//   digitalWrite(Relay, HIGH); // Turn on relay
//   delay(2000);
//   digitalWrite(Relay, LOW); // Turn off relay
//   delay(2000);
// }
