#include "midi_out.h"

#include "config.h"

#include <BLE2902.h>
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>

// BLE MIDI service/characteristic UUIDs (MIDI BLE spec).
static const char *kBleMidiService = "03b80e5a-ede8-4b33-a751-6ce34ec4c700";
static const char *kBleMidiChar = "7772e5db-3868-4112-a1a9-f2669d106bf3";

static BLECharacteristic *g_bleChar = nullptr;
static bool g_bleConnected = false;

class BleCallbacks : public BLEServerCallbacks {
  void onConnect(BLEServer *server) override {
    g_bleConnected = true;
    (void)server;
  }
  void onDisconnect(BLEServer *server) override {
    g_bleConnected = false;
    server->startAdvertising();
  }
};

static void sendUart(uint8_t status, uint8_t d1, uint8_t d2) {
  Serial1.write(status);
  Serial1.write(d1 & 0x7F);
  Serial1.write(d2 & 0x7F);
}

static void sendBle(uint8_t status, uint8_t d1, uint8_t d2) {
  if (!g_bleConnected || g_bleChar == nullptr) {
    return;
  }
  uint8_t packet[5] = {0x80, 0x80, status, static_cast<uint8_t>(d1 & 0x7F),
                       static_cast<uint8_t>(d2 & 0x7F)};
  g_bleChar->setValue(packet, 5);
  g_bleChar->notify();
}

void midiBegin() {
  Serial1.begin(31250, SERIAL_8N1, -1, kMidiTxPin);

  BLEDevice::init("DataGarden");
  BLEServer *server = BLEDevice::createServer();
  server->setCallbacks(new BleCallbacks());
  BLEService *service = server->createService(kBleMidiService);
  g_bleChar = service->createCharacteristic(
      kBleMidiChar, BLECharacteristic::PROPERTY_READ |
                        BLECharacteristic::PROPERTY_WRITE |
                        BLECharacteristic::PROPERTY_NOTIFY |
                        BLECharacteristic::PROPERTY_WRITE_NR);
  g_bleChar->addDescriptor(new BLE2902());
  service->start();
  BLEAdvertising *adv = server->getAdvertising();
  adv->addServiceUUID(kBleMidiService);
  adv->start();
}

void midiNoteOn(uint8_t channel, uint8_t note, uint8_t velocity) {
  uint8_t status = 0x90 | ((channel - 1) & 0x0F);
  sendUart(status, note, velocity);
  sendBle(status, note, velocity);
}

void midiNoteOff(uint8_t channel, uint8_t note) {
  uint8_t status = 0x90 | ((channel - 1) & 0x0F);
  sendUart(status, note, 0);
  sendBle(status, note, 0);
}

void midiCc(uint8_t channel, uint8_t cc, uint8_t value) {
  uint8_t status = 0xB0 | ((channel - 1) & 0x0F);
  sendUart(status, cc, value);
  sendBle(status, cc, value);
}

void midiLoop() {}
