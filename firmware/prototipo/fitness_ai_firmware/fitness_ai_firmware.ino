#include <Wire.h>
#include <Adafruit_LSM6DS3.h>
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>

Adafruit_LSM6DS3 lsm6ds3;

// UUIDs per il Bluetooth (devono corrispondere a quelli nell'app React)
#define SERVICE_UUID        "4fafc201-1fb5-459e-8fcc-c5c9c331914b"
#define CHARACTERISTIC_UUID "beb5483e-36e1-4688-b7f5-ea07361b26a8"

BLEServer* pServer = NULL;
BLECharacteristic* pCharacteristic = NULL;
bool deviceConnected = false;

// Gestione di chi si connette e disconnette
class MyServerCallbacks: public BLEServerCallbacks {
    void onConnect(BLEServer* pServer) {
      deviceConnected = true;
      Serial.println("✅ App connessa al bilanciere!");
    };
    void onDisconnect(BLEServer* pServer) {
      deviceConnected = false;
      Serial.println("❌ App disconnessa.");
      // Se ti allontani e cade la linea, l'ESP32 ricomincia a farsi vedere
      BLEDevice::startAdvertising();
      Serial.println("📡 In attesa di nuova connessione...");
    }
};

void setup() {
  Serial.begin(115200);
  
  // Forza i pin I2C corretti per la tua ESP32 Lite (SDA = 19, SCL = 22)
  Wire.begin(19, 22);

  Serial.println("Inizializzazione Sensore...");
  
  // Inizializza il sensore LSM6DS3 all'indirizzo 0x6B
  if (!lsm6ds3.begin_I2C(0x6B, &Wire)) { 
    Serial.println("ERRORE: Sensore non trovato! Controlla i fili.");
    while (1) { delay(10); } // Blocca tutto se c'è un problema hardware
  }
  Serial.println("✅ Sensore connesso.");
  
  // Impostazioni per il VBT (alta tolleranza agli urti, 104 letture al secondo)
  lsm6ds3.setAccelRange(LSM6DS_ACCEL_RANGE_16_G);
  lsm6ds3.setAccelDataRate(LSM6DS_RATE_104_HZ);

  // --- AVVIO BLUETOOTH ---
  Serial.println("Avvio Bluetooth...");
  BLEDevice::init("VBT-Barbell"); // Nome del dispositivo visibile dalla Web App
  
  pServer = BLEDevice::createServer();
  pServer->setCallbacks(new MyServerCallbacks());

  BLEService *pService = pServer->createService(SERVICE_UUID);

  pCharacteristic = pService->createCharacteristic(
                      CHARACTERISTIC_UUID,
                      BLECharacteristic::PROPERTY_READ   |
                      BLECharacteristic::PROPERTY_NOTIFY
                    );

  pCharacteristic->addDescriptor(new BLE2902());
  pService->start();

  BLEAdvertising *pAdvertising = BLEDevice::getAdvertising();
  pAdvertising->addServiceUUID(SERVICE_UUID);
  pAdvertising->setScanResponse(false);
  pAdvertising->setMinPreferred(0x0);
  BLEDevice::startAdvertising();
  
  Serial.println("📡 Bluetooth Pronto. Cerca 'VBT-Barbell' sulla Web App.");
}

void loop() {
  // Invia i dati SOLO se l'app React è connessa (risparmia tantissima batteria)
  if (deviceConnected) {
    sensors_event_t accel, gyro, temp;
    lsm6ds3.getEvent(&accel, &gyro, &temp);

    // 1. Prendi tutti e tre gli assi (X, Y, Z)
    float x = accel.acceleration.x;
    float y = accel.acceleration.y;
    float z = accel.acceleration.z;
    
    // 2. Calcola la Magnitudo Totale (indipendente dall'inclinazione)
    // Questo risolve il problema della gravità "storta"
    float total_accel = sqrt(x*x + y*y + z*z);
    
    // 3. Trasforma in testo con 2 decimali e invia via Bluetooth
    String dataToSend = String(total_accel, 2); 

    pCharacteristic->setValue(dataToSend.c_str());
    pCharacteristic->notify();
    
    // Invia circa 50 dati al secondo
    delay(20); 
  }
}