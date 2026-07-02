#pragma once

#include <Adafruit_NeoPixel.h>
#include <math.h>
#include "board_pins.h"

class RingLeds {
 public:
  void begin() {
    strip_.begin();
    strip_.setBrightness(80);
    clear();
  }

  void clear() {
    for (int i = 0; i < LED_NUM; i++) {
      strip_.setPixelColor(i, 0);
    }
    commit();
  }

  void showProgress(float fraction, uint32_t color) {
    fraction = constrain(fraction, 0.0f, 1.0f);
    int lit = (int)round(fraction * LED_NUM);
    for (int i = 0; i < LED_NUM; i++) {
      strip_.setPixelColor(i, i < lit ? color : 0);
    }
    commit();
  }

  void showVolumeMode(bool linked, bool muted) {
    uint32_t color = muted ? strip_.Color(180, 40, 40)
                    : linked ? strip_.Color(30, 90, 220)
                             : strip_.Color(40, 40, 50);
    for (int i = 0; i < LED_NUM; i++) {
      strip_.setPixelColor(i, linked || muted ? color : 0);
    }
    commit();
  }

  void showVolume(int level, bool muted) {
    level = constrain(level, 0, 100);
    int lit = map(level, 0, 100, 0, LED_NUM);
    uint32_t color = muted ? strip_.Color(180, 40, 40) : strip_.Color(30, 90, 220);
    for (int i = 0; i < LED_NUM; i++) {
      strip_.setPixelColor(i, i < lit ? color : 0);
    }
    commit();
  }

  void pulse(uint32_t color) {
    uint8_t phase = (millis() / 8) % 255;
    uint8_t scale = (phase < 128) ? phase * 2 : (255 - phase) * 2;
    uint8_t r = ((color >> 16) & 0xFF) * scale / 255;
    uint8_t g = ((color >> 8) & 0xFF) * scale / 255;
    uint8_t b = (color & 0xFF) * scale / 255;
    uint32_t c = strip_.Color(r, g, b);
    for (int i = 0; i < LED_NUM; i++) {
      strip_.setPixelColor(i, c);
    }
    commit();
  }

  void completionPulse() {
    const float pulse = 0.5f + 0.5f * sinf(millis() * 0.0022f);
    const uint8_t scale = 50 + (uint8_t)(pulse * 205.0f);
    const uint32_t color = strip_.Color(scale * 61 / 255, scale * 220 / 255, scale * 132 / 255);
    for (int i = 0; i < LED_NUM; i++) {
      strip_.setPixelColor(i, color);
    }
    commit();
  }

 private:
  void commit() {
    strip_.show();
    delayMicroseconds(300);
  }

  Adafruit_NeoPixel strip_{LED_NUM, LED_PIN, NEO_GRB + NEO_KHZ800};
};
