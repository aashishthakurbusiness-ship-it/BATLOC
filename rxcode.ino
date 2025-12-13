#include <BLEDevice.h>
#include <BLEScan.h>
#include <BLEAdvertisedDevice.h>
#include <SPI.h>
#include <LoRa.h>

/* ------------ CONFIG ------------ */
#define TARGET_BLE "BATLOC_TX"

#define BUZZER_PIN 25

#define LORA_SS   18
#define LORA_RST  14
#define LORA_DIO0 26
#define LORA_FREQ 433E6

#define TX_POWER -59.0
#define N 2.0
/* -------------------------------- */

BLEScan *scanner;
bool btOnline = false;

int btRSSI = -164;
int loraRSSI = -164;
float distanceM = -1;

int tilt = 0;
int shock = 0;

unsigned long lastBLE = 0;

/* BLE callback */
class ScanCB : public BLEAdvertisedDeviceCallbacks {
  void onResult(BLEAdvertisedDevice dev) {
    if (dev.getName() == TARGET_BLE) {
      btRSSI = dev.getRSSI();
      lastBLE = millis();
      btOnline = true;
    }
  }
};

float calcDist(int rssi) {
  return pow(10.0, (TX_POWER - rssi) / (10.0 * N));
}

void setup() {
  Serial.begin(115200);
  pinMode(BUZZER_PIN, OUTPUT);

  BLEDevice::init("");
  scanner = BLEDevice::getScan();
  scanner->setAdvertisedDeviceCallbacks(new ScanCB());
  scanner->setActiveScan(true);

  SPI.begin(5, 19, 27, LORA_SS);
  LoRa.setPins(LORA_SS, LORA_RST, LORA_DIO0);
  LoRa.begin(LORA_FREQ);
}

void loop() {

  /* BLE scan */
  scanner->start(1, false);

  if (millis() - lastBLE > 2000) {
    btOnline = false;
    btRSSI = -164;
    distanceM = -1;
  }

  if (btOnline) {
    distanceM = calcDist(btRSSI);
  }

  /* LoRa receive (REAL DATA) */
  int p = LoRa.parsePacket();
  if (p) {
    String s = "";
    while (LoRa.available()) s += (char)LoRa.read();
    loraRSSI = LoRa.packetRssi();

    int comma = s.indexOf(',');
    if (comma > 0) {
      tilt  = s.substring(0, comma).toInt();
      shock = s.substring(comma + 1).toInt();
    }
  }

  /* Buzzer logic */
  int buzzer = 0;
  if (distanceM > 0 && distanceM < 1.0) {
    digitalWrite(BUZZER_PIN, HIGH);
    buzzer = 1;
  } else {
    digitalWrite(BUZZER_PIN, LOW);
  }

  /* REAL JSON OUTPUT */
  Serial.print("{\"DIST\":");
  Serial.print(distanceM < 0 ? -1 : distanceM, 2);
  Serial.print(",\"BT_RSSI\":");
  Serial.print(btRSSI);
  Serial.print(",\"LORA_RSSI\":");
  Serial.print(loraRSSI);
  Serial.print(",\"TILT\":");
  Serial.print(tilt);
  Serial.print(",\"SHOCK\":");
  Serial.print(shock);
  Serial.print(",\"BUZZER\":");
  Serial.print(buzzer);
  Serial.println("}");

  delay(500);
}
