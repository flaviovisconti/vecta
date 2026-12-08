#include "imu_lsm6dsox.h"

namespace {
constexpr uint8_t REG_FIFO_CTRL1 = 0x07;
constexpr uint8_t REG_FIFO_CTRL2 = 0x08;
constexpr uint8_t REG_FIFO_CTRL3 = 0x09;
constexpr uint8_t REG_FIFO_CTRL4 = 0x0A;
constexpr uint8_t REG_INT1_CTRL  = 0x0D;
constexpr uint8_t REG_WHO_AM_I   = 0x0F;
constexpr uint8_t REG_CTRL1_XL   = 0x10;
constexpr uint8_t REG_CTRL2_G    = 0x11;
constexpr uint8_t REG_CTRL3_C    = 0x12;
constexpr uint8_t REG_FIFO_STATUS1 = 0x3A;
constexpr uint8_t REG_FIFO_TAG   = 0x78;
constexpr uint8_t TAG_GYRO  = 0x01;
constexpr uint8_t TAG_ACCEL = 0x02;
constexpr uint8_t FIFO_WATERMARK_WORDS = 24;  // ~12 coppie accel+giro = ~29 ms a 416 Hz
}

bool Imu::writeReg(uint8_t reg, uint8_t val) {
  _w->beginTransmission(_addr);
  _w->write(reg);
  _w->write(val);
  return _w->endTransmission() == 0;
}

bool Imu::readRegs(uint8_t reg, uint8_t *buf, uint8_t n) {
  _w->beginTransmission(_addr);
  _w->write(reg);
  if (_w->endTransmission(false) != 0) return false;
  if (_w->requestFrom((int)_addr, (int)n) != (int)n) return false;
  for (uint8_t i = 0; i < n; i++) buf[i] = _w->read();
  return true;
}

bool Imu::begin(TwoWire &wire) {
  _w = &wire;
  const uint8_t cand[2] = {0x6A, 0x6B};
  _addr = 0;
  for (uint8_t a : cand) {
    _addr = a;
    uint8_t id = 0;
    if (readRegs(REG_WHO_AM_I, &id, 1) && id == 0x6C) break;
    _addr = 0;
  }
  if (!_addr) return false;

  // Reset software
  writeReg(REG_CTRL3_C, 0x01);
  for (int i = 0; i < 50; i++) {
    delay(2);
    uint8_t c = 0xFF;
    if (readRegs(REG_CTRL3_C, &c, 1) && !(c & 0x01)) break;
  }

  writeReg(REG_CTRL3_C, 0x44);        // BDU + auto-incremento indirizzo
  writeReg(REG_FIFO_CTRL4, 0x00);     // FIFO in bypass mentre configuro
  writeReg(REG_CTRL1_XL, 0x6C);       // accel 416 Hz, +-8 g
  writeReg(REG_CTRL2_G,  0x64);       // giro 416 Hz, +-500 dps
  writeReg(REG_FIFO_CTRL1, FIFO_WATERMARK_WORDS);
  writeReg(REG_FIFO_CTRL2, 0x00);
  writeReg(REG_FIFO_CTRL3, 0x66);     // BDR giro e accel = 417 Hz
  writeReg(REG_INT1_CTRL, 0x08);      // INT1 = FIFO watermark
  writeReg(REG_FIFO_CTRL4, 0x06);     // FIFO in modalita' continua
  return true;
}

size_t Imu::readFifo(ImuSample *out, size_t maxN) {
  uint8_t st[2];
  if (!readRegs(REG_FIFO_STATUS1, st, 2)) return 0;
  if (st[1] & 0x40) _overrun = true;           // FIFO_OVR_IA
  uint16_t level = st[0] | ((st[1] & 0x03) << 8);

  size_t n = 0;
  uint8_t w[7];
  while (level > 0 && n < maxN) {
    if (!readRegs(REG_FIFO_TAG, w, 7)) break;
    level--;
    uint8_t tag = w[0] >> 3;
    int16_t x = (int16_t)(w[1] | (w[2] << 8));
    int16_t y = (int16_t)(w[3] | (w[4] << 8));
    int16_t z = (int16_t)(w[5] | (w[6] << 8));
    if (tag == TAG_GYRO) {
      _lastG[0] = x * GYR_RADS_PER_LSB;
      _lastG[1] = y * GYR_RADS_PER_LSB;
      _lastG[2] = z * GYR_RADS_PER_LSB;
    } else if (tag == TAG_ACCEL) {
      out[n].a[0] = x * ACC_MPS2_PER_LSB;
      out[n].a[1] = y * ACC_MPS2_PER_LSB;
      out[n].a[2] = z * ACC_MPS2_PER_LSB;
      out[n].g[0] = _lastG[0];
      out[n].g[1] = _lastG[1];
      out[n].g[2] = _lastG[2];
      n++;
    }
  }
  return n;
}
