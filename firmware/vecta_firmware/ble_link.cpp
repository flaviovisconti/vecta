#include "ble_link.h"
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>

namespace {
BLEServer *gServer = nullptr;
BLECharacteristic *gLive = nullptr, *gRep = nullptr, *gStatus = nullptr, *gCmd = nullptr;
volatile bool gConnected = false;
volatile uint8_t gPendingCmd = 0;

class ServerCb : public BLEServerCallbacks {
  void onConnect(BLEServer *) override { gConnected = true; }
  void onDisconnect(BLEServer *) override {
    gConnected = false;
    BLEDevice::startAdvertising();
  }
};

class CmdCb : public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic *c) override {
    if (c->getLength() >= 1) gPendingCmd = c->getData()[0];
  }
};
}

void BleLink::begin() {
  uint64_t mac = ESP.getEfuseMac();
  char name[16];
  snprintf(name, sizeof(name), "VECTA-%02X%02X", (unsigned)((mac >> 32) & 0xFF), (unsigned)((mac >> 40) & 0xFF));
  BLEDevice::init(name);
  BLEDevice::setPower(BLE_TX_POWER);
  gServer = BLEDevice::createServer();
  gServer->setCallbacks(new ServerCb());

  BLEService *svc = gServer->createService(BLE_SERVICE_UUID);
  gLive = svc->createCharacteristic(BLE_LIVE_UUID, BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_NOTIFY);
  gRep = svc->createCharacteristic(BLE_REP_UUID, BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_NOTIFY);
  gStatus = svc->createCharacteristic(BLE_STATUS_UUID, BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_NOTIFY);
  gCmd = svc->createCharacteristic(BLE_CMD_UUID, BLECharacteristic::PROPERTY_WRITE | BLECharacteristic::PROPERTY_WRITE_NR);
  gLive->addDescriptor(new BLE2902());
  gRep->addDescriptor(new BLE2902());
  gStatus->addDescriptor(new BLE2902());
  gCmd->setCallbacks(new CmdCb());
  svc->start();

  BLEAdvertising *adv = BLEDevice::getAdvertising();
  adv->addServiceUUID(BLE_SERVICE_UUID);
  adv->setScanResponse(true);
  adv->setMinPreferred(0x06);
  adv->setMaxPreferred(0x12);
  BLEDevice::startAdvertising();
}

bool BleLink::connected() const { return gConnected; }

void BleLink::sendRep(const RepResult &r) {
  if (!gRep) return;   // Bluetooth non avviato (ENABLE_BLE = 0)
  RepPacket p;
  p.version = 1;
  p.repNo = r.repNo;
  p.mcv_mmps = (uint16_t)constrain(r.mcv * 1000.0f, 0.0f, 65535.0f);
  p.pv_mmps = (uint16_t)constrain(r.pv * 1000.0f, 0.0f, 65535.0f);
  p.rom_mm = (uint16_t)constrain(r.rom * 1000.0f, 0.0f, 65535.0f);
  p.conc_ms = (uint16_t)constrain(r.concS * 1000.0f, 0.0f, 65535.0f);
  p.velLossPct = (uint8_t)constrain(r.velLoss, 0.0f, 100.0f);
  p.flags = 0;
  p.t_ms = r.tMs;
  gRep->setValue((uint8_t *)&p, sizeof(p));   // il valore resta leggibile anche se la notifica si perde
  if (gConnected) gRep->notify();
}

void BleLink::sendStatus(const StatusPacket &s) {
  if (!gStatus) return;
  gStatus->setValue((uint8_t *)&s, sizeof(s));
  if (gConnected) gStatus->notify();
}

void BleLink::sendLive(float totalAccel) {
  if (!gConnected || !gLive) return;
  char buf[16];
  snprintf(buf, sizeof(buf), "%.2f", totalAccel);
  gLive->setValue((uint8_t *)buf, strlen(buf));
  gLive->notify();
}

uint8_t BleLink::takeCommand() {
  uint8_t c = gPendingCmd;
  gPendingCmd = 0;
  return c;
}
