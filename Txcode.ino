#include <BLEDevice.h>
#include <BLEServer.h>
#include <SPI.h>
#include <LoRa.h>

/* ------------ CONFIG ------------ */
#define BLE_NAME "BATLOC_TX"

#define TILT_PIN  26
#define SHOCK_PIN 27

#define LORA_SS   18
#define LORA_RST  14
#define LORA_DIO0 26
#define LORA_FREQ 433E6
/* -------------------------------- */

void setup() {
  Serial.begin(115200);

  pinMode(TILT_PIN, INPUT);
  pinMode(SHOCK_PIN, INPUT);

  /* BLE Advertiser */
  BLEDevice::init(BLE_NAME);
  BLEServer *pServer = BLEDevice::createServer();
  BLEAdvertising *pAdvertising = BLEDevice::getAdvertising();
  pAdvertising->start();

  /* LoRa */
  SPI.begin(5, 19, 27, LORA_SS);
  LoRa.setPins(LORA_SS, LORA_RST, LORA_DIO0);
  LoRa.begin(LORA_FREQ);
}

void loop() {
  int tilt  = digitalRead(TILT_PIN);
  int shock = digitalRead(SHOCK_PIN);

  /* Send REAL sensor data via LoRa */
  String payload = String(tilt) + "," + String(shock);
  LoRa.beginPacket();
  LoRa.print(payload);
  LoRa.endPacket();

  delay(500);
}
