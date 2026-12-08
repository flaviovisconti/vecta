#include "feedback_led.h"
#include <math.h>

void FeedbackLed::set(uint8_t r, uint8_t g, uint8_t b) { neopixelWrite(PIN_LED, r, g, b); }

void FeedbackLed::begin() { set(0, 0, 0); }

void FeedbackLed::flashRep(float vl) {
  if (vl < VL_YELLOW_PCT)      { _fr = 0;         _fg = LED_LEVEL; _fb = 0; }
  else if (vl < VL_RED_PCT)    { _fr = LED_LEVEL; _fg = LED_LEVEL * 0.6f; _fb = 0; }
  else                         { _fr = LED_LEVEL; _fg = 0;         _fb = 0; }
  _flashUntil = millis() + 800;
}

void FeedbackLed::update(MotionState st, bool ble) {
  uint32_t now = millis();
  if ((int32_t)(_flashUntil - now) > 0) { set(_fr, _fg, _fb); return; }
  switch (st) {
    case MotionState::CALIBRATING: {
      float k = 0.25f + 0.75f * (0.5f + 0.5f * sinf(now * 0.008f));
      set(LED_LEVEL * k, LED_LEVEL * k * 0.7f, 0);
      break;
    }
    case MotionState::STILL:
      if (ble) set(0, LED_LEVEL / 4, 0);
      else     set(0, 0, LED_LEVEL / 3);
      break;
    case MotionState::MOVING:
      set(LED_LEVEL / 5, LED_LEVEL / 5, LED_LEVEL / 5);
      break;
  }
}

void FeedbackLed::error() {
  for (int i = 0; i < 6; i++) {
    set(LED_LEVEL, 0, 0); delay(150);
    set(0, 0, 0);         delay(150);
  }
}
