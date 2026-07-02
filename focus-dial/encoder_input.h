#pragma once

#include <Arduino.h>
#include "board_pins.h"

enum class EncEvent : uint8_t {
  None,
  RotateCW,
  RotateCCW,
  SingleClick,
  DoubleClick,
};

class EncoderInput {
 public:
  void begin() {
    pinMode(ENCODER_A_PIN, INPUT_PULLUP);
    pinMode(ENCODER_B_PIN, INPUT_PULLUP);
    pinMode(SWITCH_PIN, INPUT_PULLUP);
    attachInterrupt(digitalPinToInterrupt(ENCODER_A_PIN), &EncoderInput::onRotate, CHANGE);
    attachInterrupt(digitalPinToInterrupt(SWITCH_PIN), &EncoderInput::onButton, CHANGE);
  }

  EncEvent poll() {
    EncEvent event = EncEvent::None;

    int steps = 0;
    noInterrupts();
    steps = pendingSteps_;
    pendingSteps_ = 0;
    interrupts();

    if (steps > 0) {
      event = EncEvent::RotateCW;
    } else if (steps < 0) {
      event = EncEvent::RotateCCW;
    }

    ButtonAction action = ButtonAction::None;
    noInterrupts();
    action = pendingButton_;
    pendingButton_ = ButtonAction::None;
    interrupts();

    if (action == ButtonAction::Single) {
      event = EncEvent::SingleClick;
    } else if (action == ButtonAction::Double) {
      event = EncEvent::DoubleClick;
    }

    return event;
  }

 private:
  enum class ButtonAction : uint8_t { None, Single, Double };

  volatile int pendingSteps_ = 0;
  volatile int lastA_ = -1;
  volatile bool buttonDown_ = false;
  volatile unsigned long buttonDownMs_ = 0;
  volatile int clickCount_ = 0;
  volatile unsigned long lastClickMs_ = 0;
  volatile ButtonAction pendingButton_ = ButtonAction::None;

  inline static EncoderInput* instance_ = nullptr;

  static void onRotate() {
    if (!instance_) return;
    instance_->handleRotate();
  }

  static void onButton() {
    if (!instance_) return;
    instance_->handleButton();
  }

  void handleRotate() {
    int a = digitalRead(ENCODER_A_PIN);
    if (a == lastA_) return;
    int b = digitalRead(ENCODER_B_PIN);
    pendingSteps_ += (b == a) ? -1 : 1;
    lastA_ = a;
  }

  void handleButton() {
    bool pressed = !digitalRead(SWITCH_PIN);
    unsigned long now = millis();

    if (pressed && !buttonDown_) {
      buttonDown_ = true;
      buttonDownMs_ = now;
    } else if (!pressed && buttonDown_) {
      buttonDown_ = false;
      if (now - buttonDownMs_ < 25) return;

      if (clickCount_ == 0) {
        clickCount_ = 1;
        lastClickMs_ = now;
      } else if (now - lastClickMs_ <= 350) {
        clickCount_ = 2;
        pendingButton_ = ButtonAction::Double;
        clickCount_ = 0;
      } else {
        pendingButton_ = ButtonAction::Single;
        clickCount_ = 0;
      }
    }
  }

  friend void initEncoderInput(EncoderInput& enc);

 public:
  void serviceButtonTimeout() {
    if (clickCount_ == 1 && millis() - lastClickMs_ > 350) {
      noInterrupts();
      pendingButton_ = ButtonAction::Single;
      clickCount_ = 0;
      interrupts();
    }
  }
};

inline void initEncoderInput(EncoderInput& enc) {
  EncoderInput::instance_ = &enc;
  enc.begin();
}
