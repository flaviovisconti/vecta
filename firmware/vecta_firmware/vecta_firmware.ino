// ============================================================
//  VECTA - firmware sensore VBT (ESP32-C3 + LSM6DSOX)
//
//  Scheda Arduino : "ESP32C3 Dev Module"
//  USB CDC On Boot: Enabled
//  Serial Monitor : 115200 baud
//
//  Struttura (tutti i file nella stessa cartella):
//    config.h            pin, costanti e soglie (da qui si regola tutto)
//    imu_lsm6dsox.*      driver IMU con FIFO a 416 Hz e interrupt
//    vbt_engine.*        orientamento, velocita' verticale, ZUPT, rilevamento rep
//    feedback_led.*      LED D1: stato e perdita di velocita'
//    ble_link.*          Bluetooth: rep, stato, comandi
//
//  Comandi da Serial Monitor:  z = nuova serie   c = ricalibra
//                              d = flusso CSV completo (per tarare l'algoritmo)
//                              s = stato          h = aiuto
// ============================================================
#include <Wire.h>
#include <esp_system.h>
#include "config.h"
#include "imu_lsm6dsox.h"
#include "vbt_engine.h"
#include "feedback_led.h"
#include "ble_link.h"

static Imu         imu;
static VbtEngine   engine;
static FeedbackLed led;
static BleLink     ble;

static TaskHandle_t  imuTaskHandle = nullptr;
static QueueHandle_t repQueue = nullptr;
static QueueHandle_t dbgQueue = nullptr;
static volatile bool    dbgOn = false;
static volatile uint8_t imuCmd = 0;       // comandi eseguiti dal task IMU (niente corse critiche)
static volatile float   lastAccMag = GRAVITY;

struct DbgSample {
  uint32_t tUs;
  float a[3], g[3];
  float aVert, v, z;
  uint8_t st;
};

void IRAM_ATTR imuIsr() {
  BaseType_t hp = pdFALSE;
  vTaskNotifyGiveFromISR(imuTaskHandle, &hp);
}

// ---------- task IMU: legge la FIFO e fa girare l'algoritmo ----------
static void imuTaskFn(void *) {
  static ImuSample buf[48];
  for (;;) {
    ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(40));   // interrupt FIFO, oppure controllo ogni 40 ms

    uint8_t c = imuCmd;
    if (c) {
      imuCmd = 0;
      if (c == CMD_RESET_SET)  engine.resetSet();
      if (c == CMD_RECALIBRATE) engine.recalibrate();
    }

    size_t n;
    do {
      n = imu.readFifo(buf, 48);
      if (imu.overrun()) engine.invalidate();
      for (size_t i = 0; i < n; i++) {
        RepResult r;
        if (engine.update(buf[i], r)) xQueueSend(repQueue, &r, 0);
        lastAccMag = sqrtf(buf[i].a[0] * buf[i].a[0] + buf[i].a[1] * buf[i].a[1] + buf[i].a[2] * buf[i].a[2]);
        if (dbgOn) {
          DbgSample d;
          d.tUs = micros();
          for (int k = 0; k < 3; k++) { d.a[k] = buf[i].a[k]; d.g[k] = buf[i].g[k]; }
          d.aVert = engine.vertAccel(); d.v = engine.velocity(); d.z = engine.displacement();
          d.st = (uint8_t)engine.state();
          xQueueSend(dbgQueue, &d, 0);
        }
      }
    } while (n == 48);
  }
}

// ---------- utilita' ----------
static uint16_t readBatteryMv() {
  uint32_t s = 0;
  for (int i = 0; i < 8; i++) s += analogReadMilliVolts(PIN_VBAT_SENSE);
  return (uint16_t)((s / 8.0f) * VBAT_DIVIDER);
}

static void printHelp() {
  Serial.println("Comandi: z = nuova serie | c = ricalibra | d = CSV on/off | s = stato | h = aiuto");
}

static void handleSerial() {
  while (Serial.available()) {
    char ch = Serial.read();
    if (ch == 'z') { imuCmd = CMD_RESET_SET;   Serial.println("Nuova serie."); }
    else if (ch == 'c') { imuCmd = CMD_RECALIBRATE; Serial.println("Ricalibrazione: tieni il sensore fermo 1 s."); }
    else if (ch == 'd') {
      dbgOn = !dbgOn;
      if (dbgOn) Serial.println("t_us,ax,ay,az,gx,gy,gz,a_vert,v,z,state");
      else       Serial.println("CSV spento.");
    }
    else if (ch == 's') {
      Serial.printf("stato=%d reps=%u v=%.3f m/s vbat=%u mV carica=%s BLE=%s\n",
                    (int)engine.state(), engine.reps(), engine.velocity(), readBatteryMv(),
                    digitalRead(PIN_CHG_STAT) == LOW ? "si" : "no", ble.connected() ? "connesso" : "no");
    }
    else if (ch == 'h') printHelp();
  }
}

static void drainDebug() {
  DbgSample d;
  int guard = 0;
  while (guard++ < 64 && xQueueReceive(dbgQueue, &d, 0) == pdTRUE) {
    Serial.printf("%lu,%.4f,%.4f,%.4f,%.5f,%.5f,%.5f,%.4f,%.4f,%.4f,%u\n",
                  (unsigned long)d.tUs, d.a[0], d.a[1], d.a[2], d.g[0], d.g[1], d.g[2],
                  d.aVert, d.v, d.z, d.st);
  }
}

// Mostra con il LED (e sulla seriale) perche' la scheda si e' riavviata.
//   blu = accensione normale | viola = brownout (alimentazione) | rosso = crash (panic)
//   arancio = watchdog | ciano = riavvio software (es. IMU non trovato) | bianco = altro
static void showResetReason() {
  esp_reset_reason_t r = esp_reset_reason();
  const char *n = "altro"; uint8_t R = 30, G = 30, B = 30;
  switch (r) {
    case ESP_RST_POWERON:  n = "accensione";            R = 0;  G = 0;  B = 40; break;
    case ESP_RST_BROWNOUT: n = "BROWNOUT (tensione)";   R = 40; G = 0;  B = 40; break;
    case ESP_RST_PANIC:    n = "PANIC (crash)";         R = 40; G = 0;  B = 0;  break;
    case ESP_RST_INT_WDT:
    case ESP_RST_TASK_WDT:
    case ESP_RST_WDT:      n = "WATCHDOG";              R = 40; G = 20; B = 0;  break;
    case ESP_RST_SW:       n = "riavvio software";      R = 0;  G = 30; B = 30; break;
    default: break;
  }
  Serial.printf("Motivo dell'ultimo riavvio: %s (codice %d)\n", n, (int)r);
  neopixelWrite(PIN_LED, R, G, B);
  delay(1500);
  neopixelWrite(PIN_LED, 0, 0, 0);
}

// ---------- setup ----------
void setup() {
  setCpuFrequencyMhz(CPU_MHZ);
  Serial.begin(115200);
  delay(800);
  Serial.println("\n=== VECTA firmware ===");
  showResetReason();

  pinMode(PIN_BOOT, INPUT_PULLUP);
  pinMode(PIN_CHG_STAT, INPUT_PULLUP);
  pinMode(PIN_IMU_INT1, INPUT);
  analogReadResolution(12);

  led.begin();
  Wire.begin(PIN_SDA, PIN_SCL);
  Wire.setClock(400000);

  if (!imu.begin(Wire)) {
    Serial.println("ERRORE: LSM6DSOX non trovato (controlla SDA/SCL e alimentazione). Riavvio...");
    led.error();
    ESP.restart();
  }
  Serial.printf("IMU ok (0x%02X). Tieni il sensore fermo per la calibrazione...\n", imu.address());

  engine.begin();
#if ENABLE_BLE
  ble.begin();
#endif

  repQueue = xQueueCreate(8, sizeof(RepResult));
  dbgQueue = xQueueCreate(256, sizeof(DbgSample));
  xTaskCreate(imuTaskFn, "imu", 6144, nullptr, 10, &imuTaskHandle);
  attachInterrupt(digitalPinToInterrupt(PIN_IMU_INT1), imuIsr, RISING);
  printHelp();
}

// ---------- loop: comunicazioni, LED, stato ----------
void loop() {
  static uint32_t tLed = 0, tStatus = 0, tLive = 0;
  static MotionState lastState = MotionState::CALIBRATING;
  uint32_t now = millis();

  handleSerial();

  uint8_t bc = ble.takeCommand();
  if (bc == CMD_TOGGLE_DEBUG) dbgOn = !dbgOn;
  else if (bc) imuCmd = bc;

  RepResult r;
  while (xQueueReceive(repQueue, &r, 0) == pdTRUE) {
    Serial.printf("REP %u | MCV %.2f m/s | PV %.2f m/s | ROM %.0f cm | conc %.2f s | VL %.0f%%\n",
                  r.repNo, r.mcv, r.pv, r.rom * 100.0f, r.concS, r.velLoss);
    ble.sendRep(r);
    led.flashRep(r.velLoss);
  }

  if (now - tLed >= 40) {
    tLed = now;
    led.update(engine.state(), ble.connected());
  }

  MotionState st = engine.state();
  if (st != lastState || now - tStatus >= 1000) {
    if (st != lastState && st == MotionState::STILL && lastState == MotionState::CALIBRATING)
      Serial.println("Calibrato. Pronto.");
    lastState = st;
    tStatus = now;
    StatusPacket sp;
    sp.version = 1;
    sp.state = (uint8_t)st;
    sp.reps = engine.reps();
    sp.charging = digitalRead(PIN_CHG_STAT) == LOW ? 1 : 0;
    sp.vbat_mV = readBatteryMv();
    sp.vel_mmps = (int16_t)constrain(engine.velocity() * 1000.0f, -32000.0f, 32000.0f);
    ble.sendStatus(sp);
  }

  if (ble.connected() && now - tLive >= 50) {     // compatibilita' col vecchio flusso (testo)
    tLive = now;
    ble.sendLive(lastAccMag);
  }

  if (dbgOn) drainDebug();
  delay(dbgOn ? 1 : 5);
}
