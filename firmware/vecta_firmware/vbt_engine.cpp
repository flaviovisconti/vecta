#include "vbt_engine.h"
#include <math.h>

namespace {
inline float norm3(const float v[3]) { return sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]); }
constexpr uint32_t CAL_SAMPLES   = (uint32_t)(CAL_TIME_S * IMU_ODR_HZ);
constexpr uint32_t STILL_SAMPLES = (uint32_t)(STILL_TIME_S * IMU_ODR_HZ);
constexpr uint32_t QUIET_FORCE_SAMPLES = (uint32_t)(QUIET_FORCE_S * IMU_ODR_HZ);
constexpr uint32_t END_HOLD_SAMPLES = (uint32_t)(END_HOLD_S * IMU_ODR_HZ);
constexpr float EMA_ALPHA = 0.005f;   // media lenta dell'accelerazione (~0.5 s)
constexpr float DEV_ALPHA = 0.02f;    // filtro sulla deviazione (~0.12 s)
}

void VbtEngine::begin() {
  _q0 = 1; _q1 = _q2 = _q3 = 0;
  _gb[0] = _gb[1] = _gb[2] = 0;
  _g0 = GRAVITY;
  _emaInit = false;
  _t = 0;
  resetSet();
  startCalibration();
}

void VbtEngine::startCalibration() {
  _state = MotionState::CALIBRATING;
  _calCnt = 0;
  _calSumG[0] = _calSumG[1] = _calSumG[2] = 0;
  _calSumA = 0;
  _v = _z = 0;
  _lobe = false; _armed = false;
}

void VbtEngine::recalibrate() { startCalibration(); }

void VbtEngine::resetSet() {
  _repNo = 0;
  _bestMcv = 0;
  _lobe = false;
}

void VbtEngine::invalidate() { _lobe = false; _armed = false; }

void VbtEngine::mahony(const float a[3], const float g[3], float kp, bool useAcc) {
  float gx = g[0], gy = g[1], gz = g[2];
  if (useAcc) {
    float n = norm3(a);
    if (n > 1e-3f) {
      float inv = 1.0f / n;
      float ax = a[0] * inv, ay = a[1] * inv, az = a[2] * inv;
      float hvx = _q1 * _q3 - _q0 * _q2;
      float hvy = _q0 * _q1 + _q2 * _q3;
      float hvz = _q0 * _q0 - 0.5f + _q3 * _q3;
      float hex = ay * hvz - az * hvy;
      float hey = az * hvx - ax * hvz;
      float hez = ax * hvy - ay * hvx;
      gx += 2.0f * kp * hex;
      gy += 2.0f * kp * hey;
      gz += 2.0f * kp * hez;
    }
  }
  gx *= 0.5f * IMU_DT; gy *= 0.5f * IMU_DT; gz *= 0.5f * IMU_DT;
  float qa = _q0, qb = _q1, qc = _q2;
  _q0 += -qb * gx - qc * gy - _q3 * gz;
  _q1 +=  qa * gx + qc * gz - _q3 * gy;
  _q2 +=  qa * gy - qb * gz + _q3 * gx;
  _q3 +=  qa * gz + qb * gy - qc * gx;
  float nq = 1.0f / sqrtf(_q0 * _q0 + _q1 * _q1 + _q2 * _q2 + _q3 * _q3);
  _q0 *= nq; _q1 *= nq; _q2 *= nq; _q3 *= nq;
}

// Chiude la fase concentrica in corso. Ritorna true se e' una ripetizione valida.
bool VbtEngine::finishLobe(RepResult &rep) {
  _lobe = false;
  _armed = false;
  float dur = _lastAboveT - _anchorT;
  float rom = _lastAboveZ - _anchorZ;
  if (dur < MIN_CONC_S || rom < MIN_ROM_M || _peak < MIN_PEAK_MPS) return false;
  float mcv = rom / dur;
  _repNo++;
  if (mcv > _bestMcv) _bestMcv = mcv;
  rep.repNo = _repNo;
  rep.mcv = mcv;
  rep.pv = _peak;
  rep.rom = rom;
  rep.concS = dur;
  rep.velLoss = _bestMcv > 0 ? fmaxf(0.0f, (_bestMcv - mcv) / _bestMcv * 100.0f) : 0.0f;
  rep.tMs = millis();
  return true;
}

bool VbtEngine::update(const ImuSample &s, RepResult &rep) {
  bool repDone = false;
  _t += IMU_DT;

  const float an = norm3(s.a);

  // --- media lenta e deviazione dell'accelerazione ---
  if (!_emaInit) {
    for (int i = 0; i < 3; i++) _aEma[i] = s.a[i];
    _emaInit = true;
  }
  float d[3];
  for (int i = 0; i < 3; i++) {
    _aEma[i] += EMA_ALPHA * (s.a[i] - _aEma[i]);
    d[i] = s.a[i] - _aEma[i];
  }
  _devLp += DEV_ALPHA * (norm3(d) - _devLp);

  // --- giroscopio senza bias ---
  float g[3] = {s.g[0] - _gb[0], s.g[1] - _gb[1], s.g[2] - _gb[2]};
  const float gmag = norm3(g);

  // --- orientamento ---
  float kp;
  bool useAcc;
  if (_state == MotionState::CALIBRATING)      { kp = KP_CAL;   useAcc = true; }
  else if (_state == MotionState::STILL)       { kp = KP_STILL; useAcc = true; }
  else { kp = KP_MOVE; useAcc = fabsf(an / _g0 - 1.0f) < ACC_GATE; }
  mahony(s.a, g, kp, useAcc);

  // vettore "su" nel riferimento del sensore e accelerazione verticale
  const float ux = 2.0f * (_q1 * _q3 - _q0 * _q2);
  const float uy = 2.0f * (_q0 * _q1 + _q2 * _q3);
  const float uz = _q0 * _q0 - _q1 * _q1 - _q2 * _q2 + _q3 * _q3;
  _aVert = s.a[0] * ux + s.a[1] * uy + s.a[2] * uz - _g0;

  switch (_state) {
    case MotionState::CALIBRATING: {
      // calibrazione: serve che il sensore sia fermo (giro grezzo < ~10 dps)
      bool quiet = _devLp < STILL_DEV_MPS2 && norm3(s.g) < 0.17f;
      if (quiet) {
        _calCnt++;
        _calSumG[0] += s.g[0]; _calSumG[1] += s.g[1]; _calSumG[2] += s.g[2];
        _calSumA += an;
        if (_calCnt >= CAL_SAMPLES) {
          _gb[0] = (float)(_calSumG[0] / _calCnt);
          _gb[1] = (float)(_calSumG[1] / _calCnt);
          _gb[2] = (float)(_calSumG[2] / _calCnt);
          _g0 = (float)(_calSumA / _calCnt);
          _v = _z = 0;
          _stillSamples = 0;
          _state = MotionState::STILL;
        }
      } else {
        _calCnt = 0;
        _calSumG[0] = _calSumG[1] = _calSumG[2] = 0;
        _calSumA = 0;
      }
      break;
    }

    case MotionState::STILL: {
      // il sensore e' fermo: v = 0 e affino bias e g
      _v = 0; _z = 0;
      _stillSamples++;
      // affino bias e g solo se e' davvero fermo (non nei primi istanti di un movimento)
      if (_devLp < STILL_DEV_MPS2 && gmag < STILL_GYRO_RADS && _moveCnt == 0 && fabsf(_aVert) < 0.15f) {
        for (int i = 0; i < 3; i++) _gb[i] += 0.002f * (s.g[i] - _gb[i]);
        _g0 += 0.002f * (an - _g0);
      }
      if (fabsf(_aVert) > MOVE_START_MPS2) _moveCnt++;
      else if (_moveCnt) _moveCnt--;
      if (_moveCnt >= MOVE_START_COUNT) {
        if (_stillSamples * IMU_DT > NEW_SET_IDLE_S) resetSet();
        _moveCnt = 0;
        _state = MotionState::MOVING;
        _stillCnt = 0; _quietCnt = 0;
        // le prime campioni sopra soglia vengono integrati ora
        _v = _aVert * IMU_DT * MOVE_START_COUNT;
        _z = 0;
        _armed = true; _lobe = false;
        _anchorT = _t; _anchorZ = 0;
      }
      break;
    }

    case MotionState::MOVING: {
      _v += _aVert * IMU_DT;
      _z += _v * IMU_DT;

      // --- fase concentrica ---
      if (_lobe) {
        if (_v > _peak) _peak = _v;
        if (_v >= V_END_MPS) { _lastAboveT = _t; _lastAboveZ = _z; _lowCnt = 0; }
        else {
          _lowCnt++;
          if (_lowCnt >= END_HOLD_SAMPLES) repDone = finishLobe(rep);
        }
      } else {
        if (_v <= 0) _armed = true;                       // dopo la discesa (o da fermo) v e' <= 0
        if (_v <= V_BEGIN_MPS) {                          // ultimo istante "quasi fermo": inizio della salita
          _anchorT = _t; _anchorZ = _z;
        } else if (_armed) {
          _lobe = true; _armed = false;
          _peak = _v; _lowCnt = 0;
          _lastAboveT = _t; _lastAboveZ = _z;
        }
      }

      // --- ritorno al fermo (ZUPT) ---
      bool quiet = _devLp < STILL_DEV_MPS2 && gmag < STILL_GYRO_RADS;
      bool still = quiet && fabsf(_v) < STILL_VMAX_MPS;
      _stillCnt = still ? _stillCnt + 1 : 0;
      _quietCnt = quiet ? _quietCnt + 1 : 0;
      // Se il sensore e' fermo da piu' di QUIET_FORCE_S azzero comunque la velocita'
      // (altrimenti una deriva grande bloccherebbe per sempre le misure).
      if (_stillCnt >= STILL_SAMPLES || _quietCnt >= QUIET_FORCE_SAMPLES) {
        if (_lobe) repDone = finishLobe(rep) || repDone;
        _state = MotionState::STILL;
        _stillSamples = _stillCnt;
        _v = 0; _z = 0;
        _moveCnt = 0;
      }
      break;
    }
  }
  return repDone;
}
