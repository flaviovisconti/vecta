// VECTA - test hardware (bring-up) per PCB v1
// Scheda: "ESP32C3 Dev Module", USB CDC On Boot = Enabled, Serial Monitor 115200.
// Nessuna libreria esterna: LED con neopixelWrite() (incluso nel core ESP32), IMU con Wire.
//
// Pin ricavati da vecta_v1.kicad_sch:
//   IO0 = VBAT_SENSE   IO3 = IMU_INT1   IO4 = SDA   IO5 = SCL
//   IO6 = LED_DIN      IO9 = BOOT       IO10 = CHG_STAT

#include <Wire.h>

#define PIN_VBAT_SENSE 0
#define PIN_IMU_INT1   3
#define PIN_SDA        4
#define PIN_SCL        5
#define PIN_LED        6
#define PIN_BOOT       9
#define PIN_CHG_STAT   10

#define REG_WHO_AM_I   0x0F
#define REG_CTRL1_XL   0x10
#define REG_CTRL2_G    0x11
#define REG_OUTX_L_G   0x22
#define REG_OUTX_L_A   0x28

uint8_t imuAddr = 0;

bool writeReg(uint8_t reg, uint8_t val) {
  Wire.beginTransmission(imuAddr);
  Wire.write(reg);
  Wire.write(val);
  return Wire.endTransmission() == 0;
}

bool readRegs(uint8_t reg, uint8_t *buf, uint8_t n) {
  Wire.beginTransmission(imuAddr);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom((int)imuAddr, (int)n) != n) return false;
  for (uint8_t i = 0; i < n; i++) buf[i] = Wire.read();
  return true;
}

void scanI2C() {
  Serial.println("--- Scansione I2C ---");
  int found = 0;
  for (uint8_t a = 0x08; a < 0x78; a++) {
    Wire.beginTransmission(a);
    if (Wire.endTransmission() == 0) {
      Serial.printf("Trovato dispositivo a 0x%02X\n", a);
      if (a == 0x6A || a == 0x6B) imuAddr = a;
      found++;
    }
  }
  if (!found) Serial.println("Nessun dispositivo I2C: controlla SDA/SCL, pull-up e 3V3 dell'IMU.");
}

void initIMU() {
  if (!imuAddr) { Serial.println("IMU non trovato."); return; }
  uint8_t id = 0;
  readRegs(REG_WHO_AM_I, &id, 1);
  Serial.printf("WHO_AM_I = 0x%02X (atteso 0x6C per LSM6DSOX) -> %s\n", id, id == 0x6C ? "OK" : "DIVERSO");
  writeReg(REG_CTRL1_XL, 0x44);  // accel 104 Hz, +-16 g
  writeReg(REG_CTRL2_G,  0x4C);  // giroscopio 104 Hz, +-2000 dps
}

void setup() {
  Serial.begin(115200);
  delay(1500);  // tempo per aprire il monitor seriale
  Serial.println("\n=== VECTA test hardware ===");

  pinMode(PIN_BOOT, INPUT_PULLUP);
  pinMode(PIN_CHG_STAT, INPUT_PULLUP);
  pinMode(PIN_IMU_INT1, INPUT);
  analogReadResolution(12);

  Wire.begin(PIN_SDA, PIN_SCL);
  Wire.setClock(400000);
  scanI2C();
  initIMU();
}

void loop() {
  // LED D1: rosso -> verde -> blu (luminosita' bassa)
  static uint8_t step = 0;
  static uint32_t tLed = 0;
  if (millis() - tLed > 600) {
    tLed = millis();
    const uint8_t c[3][3] = {{30,0,0},{0,30,0},{0,0,30}};
    neopixelWrite(PIN_LED, c[step][0], c[step][1], c[step][2]);
    step = (step + 1) % 3;
  }

  // Dati ogni 300 ms
  static uint32_t tPrint = 0;
  if (millis() - tPrint > 300) {
    tPrint = millis();
    if (imuAddr) {
      uint8_t b[12];
      if (readRegs(REG_OUTX_L_G, b, 12)) {
        int16_t gx = b[0] | (b[1] << 8), gy = b[2] | (b[3] << 8), gz = b[4] | (b[5] << 8);
        int16_t ax = b[6] | (b[7] << 8), ay = b[8] | (b[9] << 8), az = b[10] | (b[11] << 8);
        const float sa = 0.488f / 1000.0f;   // g per LSB a +-16 g
        const float sg = 70.0f / 1000.0f;    // dps per LSB a +-2000 dps
        Serial.printf("ACC[g] %.2f %.2f %.2f | GYR[dps] %.1f %.1f %.1f | ",
                      ax * sa, ay * sa, az * sa, gx * sg, gy * sg, gz * sg);
      } else {
        Serial.print("lettura IMU fallita | ");
      }
    }
    Serial.printf("BOOT=%s CHG_STAT=%d INT1=%d VBAT_SENSE=%d mV\n",
                  digitalRead(PIN_BOOT) ? "rilasciato" : "PREMUTO",
                  digitalRead(PIN_CHG_STAT), digitalRead(PIN_IMU_INT1),
                  analogReadMilliVolts(PIN_VBAT_SENSE));
  }
}
