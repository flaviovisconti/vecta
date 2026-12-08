#pragma once
#include "config.h"
#include "vbt_engine.h"

// Comandi che l'app puo' scrivere sulla caratteristica CMD (1 byte)
enum BleCommand : uint8_t { CMD_RESET_SET = 0x01, CMD_RECALIBRATE = 0x02, CMD_TOGGLE_DEBUG = 0x03 };

#pragma pack(push, 1)
struct RepPacket {         // 16 byte, little-endian
  uint8_t  version;        // 1
  uint8_t  repNo;
  uint16_t mcv_mmps;       // velocita' media concentrica [mm/s]
  uint16_t pv_mmps;        // velocita' di picco [mm/s]
  uint16_t rom_mm;         // escursione [mm]
  uint16_t conc_ms;        // durata concentrica [ms]
  uint8_t  velLossPct;     // perdita di velocita' vs rep migliore [%]
  uint8_t  flags;          // riservato
  uint32_t t_ms;           // millis() dell'ESP32
};
struct StatusPacket {      // 8 byte
  uint8_t  version;        // 1
  uint8_t  state;          // 0 calibrazione, 1 fermo, 2 movimento
  uint8_t  reps;           // rep nella serie
  uint8_t  charging;       // 1 = in carica
  uint16_t vbat_mV;
  int16_t  vel_mmps;
};
#pragma pack(pop)

class BleLink {
 public:
  void begin();
  bool connected() const;
  void sendRep(const RepResult &r);
  void sendStatus(const StatusPacket &s);
  void sendLive(float totalAccel);      // compatibilita' col vecchio firmware/app (testo)
  // comandi ricevuti (0 = nessuno); il chiamante li esegue
  uint8_t takeCommand();
};
