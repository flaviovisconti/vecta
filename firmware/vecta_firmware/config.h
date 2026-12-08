#pragma once
// ============================================================
//  VECTA firmware - configurazione (PCB v1)
//  Pin ricavati da vecta_v1.kicad_sch
// ============================================================
#include <Arduino.h>

// ---- Pin ----
constexpr int PIN_VBAT_SENSE = 0;   // partitore 220k/220k (R7/R8) -> rapporto 2.0
constexpr int PIN_IMU_INT1   = 3;
constexpr int PIN_SDA        = 4;
constexpr int PIN_SCL        = 5;
constexpr int PIN_LED        = 6;   // WS2812B (D1)
constexpr int PIN_BOOT       = 9;
constexpr int PIN_CHG_STAT   = 10;  // MCP73831: LOW = in carica

constexpr float VBAT_DIVIDER = 2.0f;

// ---- IMU ----
constexpr float IMU_ODR_HZ = 416.667f;           // ODR reale dell'LSM6DSOX (nominale "416 Hz")
constexpr float IMU_DT     = 1.0f / IMU_ODR_HZ;
constexpr float GRAVITY    = 9.80665f;
constexpr float ACC_MPS2_PER_LSB = 0.244e-3f * GRAVITY;       // fondo scala +-8 g
constexpr float GYR_RADS_PER_LSB = 17.5e-3f * (PI / 180.0f);  // fondo scala +-500 dps

// ---- Rilevamento di fermo (ZUPT) ----
constexpr float STILL_DEV_MPS2     = 0.15f;   // deviazione accelerazione dalla media lenta
constexpr float STILL_GYRO_RADS    = 0.052f;  // ~3 dps (dopo la sottrazione del bias)

constexpr float STILL_VMAX_MPS     = 0.25f;   // se la velocita' stimata e' maggiore non e' fermo
constexpr float STILL_TIME_S       = 0.30f;
constexpr float QUIET_FORCE_S      = 1.00f;   // fermo da cosi' tanto -> azzera v anche se la stima e' alta
constexpr float CAL_TIME_S         = 1.00f;
constexpr float MOVE_START_MPS2    = 0.50f;   // accelerazione verticale per uscire dal fermo
constexpr uint8_t MOVE_START_COUNT = 3;

// ---- Rilevamento ripetizioni (fase concentrica) ----
constexpr float V_BEGIN_MPS   = 0.05f;   // inizio fase concentrica
constexpr float V_END_MPS     = 0.05f;   // fine fase concentrica
constexpr float END_HOLD_S    = 0.08f;   // v sotto V_END per almeno questo tempo
constexpr float MIN_PEAK_MPS  = 0.12f;   // velocita' di picco minima per contare una rep
constexpr float MIN_ROM_M     = 0.10f;   // escursione minima [m]
constexpr float MIN_CONC_S    = 0.20f;   // durata minima concentrica
constexpr float NEW_SET_IDLE_S = 25.0f;  // fermo piu' lungo di questo -> nuova serie

// ---- Orientamento (filtro di Mahony) ----
constexpr float KP_CAL    = 5.0f;
constexpr float KP_STILL  = 1.0f;
constexpr float KP_MOVE   = 0.3f;
constexpr float ACC_GATE  = 0.08f;  // in movimento usa l'accelerometro solo se |a| e' entro +-8% di g

// ---- LED di feedback (soglie perdita di velocita' nella serie) ----
constexpr float VL_YELLOW_PCT = 10.0f;
constexpr float VL_RED_PCT    = 20.0f;
constexpr uint8_t LED_LEVEL   = 40;      // luminosita' massima (0-255)

// ---- Alimentazione ----
// Frequenza CPU piu' bassa e potenza radio ridotta = picchi di corrente piu' piccoli.
#define CPU_MHZ        80
#define BLE_TX_POWER   ESP_PWR_LVL_N3   // -3 dBm (basta per qualche metro). ESP_PWR_LVL_P3 = piu' portata

// ---- Bluetooth ----
#define ENABLE_BLE 1   // 0 = Bluetooth spento (utile per cercare la causa di un riavvio continuo)
#define BLE_SERVICE_UUID  "4fafc201-1fb5-459e-8fcc-c5c9c331914b"
#define BLE_LIVE_UUID     "beb5483e-36e1-4688-b7f5-ea07361b26a8"  // compatibile col vecchio firmware (testo)
#define BLE_REP_UUID      "beb54841-36e1-4688-b7f5-ea07361b26a8"  // pacchetto ripetizione (binario)
#define BLE_STATUS_UUID   "beb54842-36e1-4688-b7f5-ea07361b26a8"  // stato (binario)
#define BLE_CMD_UUID      "beb54843-36e1-4688-b7f5-ea07361b26a8"  // comandi (scrittura)
