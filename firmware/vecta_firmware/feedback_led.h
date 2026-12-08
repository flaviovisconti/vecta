#pragma once
#include "config.h"
#include "vbt_engine.h"

// LED D1 (WS2812B): stato del dispositivo e feedback di ogni ripetizione.
//   giallo che pulsa  = calibrazione (tieni fermo il sensore)
//   blu fisso tenue   = pronto, nessun telefono collegato
//   verde tenue       = pronto, telefono collegato
//   bianco tenue      = movimento
//   lampo 0.8 s dopo la rep: verde (VL < 10%), giallo (10-20%), rosso (> 20%)
class FeedbackLed {
 public:
  void begin();
  void flashRep(float velLossPct);
  void update(MotionState st, bool bleConnected);
  void error();  // lampeggio rosso bloccante (es. IMU non trovato)
 private:
  void set(uint8_t r, uint8_t g, uint8_t b);
  uint32_t _flashUntil = 0;
  uint8_t _fr = 0, _fg = 0, _fb = 0;
};
