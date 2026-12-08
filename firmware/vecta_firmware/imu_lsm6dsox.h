#pragma once
#include <Wire.h>
#include "config.h"

struct ImuSample {
  float a[3];  // m/s^2
  float g[3];  // rad/s
};

// Driver minimale per LSM6DSOX con FIFO e interrupt di watermark su INT1.
class Imu {
 public:
  bool begin(TwoWire &wire);
  // Legge dalla FIFO fino a maxN campioni (accel+giro). Ritorna il numero di campioni.
  size_t readFifo(ImuSample *out, size_t maxN);
  bool overrun() { bool o = _overrun; _overrun = false; return o; }
  uint8_t address() const { return _addr; }

 private:
  bool writeReg(uint8_t reg, uint8_t val);
  bool readRegs(uint8_t reg, uint8_t *buf, uint8_t n);
  TwoWire *_w = nullptr;
  uint8_t _addr = 0;
  bool _overrun = false;
  float _lastG[3] = {0, 0, 0};
};
