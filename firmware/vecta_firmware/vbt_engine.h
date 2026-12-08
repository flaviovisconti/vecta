#pragma once
#include "config.h"
#include "imu_lsm6dsox.h"

enum class MotionState : uint8_t { CALIBRATING = 0, STILL = 1, MOVING = 2 };

struct RepResult {
  uint8_t  repNo;
  float    mcv;      // velocita' media concentrica [m/s]
  float    pv;       // velocita' di picco concentrica [m/s]
  float    rom;      // escursione [m]
  float    concS;    // durata concentrica [s]
  float    velLoss;  // perdita di velocita' rispetto alla rep migliore della serie [%]
  uint32_t tMs;
};

// Stima della velocita' verticale del bilanciere e rilevamento delle ripetizioni.
//  - filtro di Mahony per sapere dov'e' la verticale
//  - integrazione dell'accelerazione verticale
//  - azzeramento (ZUPT) ogni volta che il sensore e' fermo
class VbtEngine {
 public:
  void begin();
  void recalibrate();
  void resetSet();
  void invalidate();                       // dopo un buco di campioni (overrun FIFO)
  bool update(const ImuSample &s, RepResult &rep);  // true se una rep e' appena finita

  MotionState state() const { return _state; }
  float velocity() const { return _v; }
  float displacement() const { return _z; }
  float vertAccel() const { return _aVert; }
  uint8_t reps() const { return _repNo; }

 private:
  void mahony(const float a[3], const float g[3], float kp, bool useAcc);
  bool finishLobe(RepResult &rep);
  void startCalibration();

  // orientamento
  float _q0 = 1, _q1 = 0, _q2 = 0, _q3 = 0;
  float _gb[3] = {0, 0, 0};   // bias giroscopio [rad/s]
  float _g0 = GRAVITY;        // modulo di g misurato

  // rilevamento fermo
  float _aEma[3] = {0, 0, 0};
  bool  _emaInit = false;
  float _devLp = 0;
  uint32_t _stillCnt = 0, _quietCnt = 0, _calCnt = 0;
  double _calSumG[3] = {0, 0, 0};
  double _calSumA = 0;
  uint8_t _moveCnt = 0;
  uint32_t _stillSamples = 0;

  // cinematica
  MotionState _state = MotionState::CALIBRATING;
  float _aVert = 0, _v = 0, _z = 0;
  float _t = 0;               // tempo da inizio [s]

  // fase concentrica
  bool  _armed = false, _lobe = false;
  float _anchorT = 0, _anchorZ = 0;
  float _lastAboveT = 0, _lastAboveZ = 0;
  float _peak = 0;
  uint32_t _lowCnt = 0;

  // serie
  uint8_t _repNo = 0;
  float _bestMcv = 0;
};
