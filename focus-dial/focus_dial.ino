// CrowPanel 1.46" Focus Dial demo
// Board: ESP32S3 Dev Module, ESP32 core 2.0.14
// Libraries: LovyanGFX, Adafruit NeoPixel, cst816t, ESP32-BLE-Keyboard

#include <Wire.h>
#include <cst816t.h>

#include "ble_volume.h"
#include "board_pins.h"
#include "display_driver.h"
#include "encoder_input.h"
#include "ring_leds.h"
#include "ui_renderer.h"

LGFX gfx;
lgfx::LGFX_Sprite uiCanvas(&gfx);

enum class AppMode : uint8_t { Home, Focus, Volume };

enum class FocusPhase : uint8_t { Setup, Running, Paused, Finished };

static EncoderInput encoder;
static RingLeds ring;
static BleVolume bleVolume;
static cst816t touch(Wire, TOUCH_RST, TOUCH_INT);

static AppMode mode = AppMode::Home;
static int homeSelection = 0;

static FocusPhase focusPhase = FocusPhase::Setup;
static int focusMinutes = 15;
static int focusTotalSec = 15 * 60;
static int focusRemainingSec = 15 * 60;
static unsigned long focusLastTickMs = 0;

static bool volumeMuted = false;
static bool needsRedraw = true;
static bool needsRingUpdate = true;
static bool lastBleLinked = false;
static unsigned long lastBlePollMs = 0;
static bool touchWasDown = false;
static unsigned long lastRedrawMs = 0;

static constexpr unsigned long kMinRedrawMs = 80;

static void requestRedraw() {
  needsRedraw = true;
  needsRingUpdate = true;
}

static void resetFocusSession() {
  focusPhase = FocusPhase::Setup;
  focusTotalSec = focusMinutes * 60;
  focusRemainingSec = focusTotalSec;
  focusLastTickMs = millis();
}

static void startFocus() {
  focusPhase = FocusPhase::Running;
  focusTotalSec = focusMinutes * 60;
  focusRemainingSec = focusTotalSec;
  focusLastTickMs = millis();
  requestRedraw();
}

static void toggleFocusPause() {
  if (focusPhase == FocusPhase::Running) {
    focusPhase = FocusPhase::Paused;
  } else if (focusPhase == FocusPhase::Paused) {
    focusPhase = FocusPhase::Running;
    focusLastTickMs = millis();
  }
  requestRedraw();
}

static void goHome() {
  mode = AppMode::Home;
  focusPhase = FocusPhase::Setup;
  resetFocusSession();
  requestRedraw();
}

static void enterMode(AppMode next) {
  mode = next;
  if (mode == AppMode::Focus) {
    resetFocusSession();
  }
  if (mode == AppMode::Volume) {
    bleVolume.ensureStarted();
    lastBleLinked = bleVolume.linked();
  }
  requestRedraw();
}

static void handleHomeEncoder(EncEvent event) {
  if (event == EncEvent::RotateCW) {
    homeSelection = 1;
    requestRedraw();
  } else if (event == EncEvent::RotateCCW) {
    homeSelection = 0;
    requestRedraw();
  } else if (event == EncEvent::SingleClick) {
    enterMode(homeSelection == 0 ? AppMode::Focus : AppMode::Volume);
  }
}

static void handleFocusEncoder(EncEvent event) {
  if (event == EncEvent::DoubleClick) {
    goHome();
    return;
  }

  if (focusPhase == FocusPhase::Finished) {
    if (event == EncEvent::SingleClick || event == EncEvent::RotateCW || event == EncEvent::RotateCCW) {
      resetFocusSession();
      requestRedraw();
    }
    return;
  }

  if (focusPhase == FocusPhase::Setup) {
    if (event == EncEvent::RotateCW) {
      focusMinutes = constrain(focusMinutes + 1, 1, 60);
      resetFocusSession();
      requestRedraw();
    } else if (event == EncEvent::RotateCCW) {
      focusMinutes = constrain(focusMinutes - 1, 1, 60);
      resetFocusSession();
      requestRedraw();
    } else if (event == EncEvent::SingleClick) {
      startFocus();
    }
    return;
  }

  if (event == EncEvent::SingleClick) {
    toggleFocusPause();
  }
}

static void handleVolumeEncoder(EncEvent event) {
  if (event == EncEvent::DoubleClick) {
    goHome();
    return;
  }

  if (event == EncEvent::RotateCW) {
    bleVolume.volumeUp(1);
    requestRedraw();
  } else if (event == EncEvent::RotateCCW) {
    bleVolume.volumeDown(1);
    requestRedraw();
  } else if (event == EncEvent::SingleClick) {
    volumeMuted = !volumeMuted;
    bleVolume.toggleMute();
    requestRedraw();
  }
}

static void pollTouch() {
  if (!touch.available()) {
    touchWasDown = false;
    return;
  }

  if (touchWasDown) return;

  uint16_t x = touch.x;
  uint16_t y = touch.y;
  if (x == 0 && y == 0) return;

  touchWasDown = true;

  if (mode != AppMode::Home) return;

  if (y >= 120 && y <= 240) {
    if (x >= 28 && x <= 178) {
      homeSelection = 0;
      enterMode(AppMode::Focus);
    } else if (x >= 182 && x <= 332) {
      homeSelection = 1;
      enterMode(AppMode::Volume);
    }
  }
}

static void updateFocusTimer() {
  if (focusPhase != FocusPhase::Running) return;

  unsigned long now = millis();
  if (now - focusLastTickMs < 1000) return;

  focusLastTickMs = now;
  if (focusRemainingSec > 0) {
    focusRemainingSec--;
    requestRedraw();
  }

  if (focusRemainingSec <= 0) {
    focusPhase = FocusPhase::Finished;
    requestRedraw();
  }
}

static void updateRing() {
  if (!needsRingUpdate) return;
  needsRingUpdate = false;

  switch (mode) {
    case AppMode::Home:
      ring.clear();
      break;

    case AppMode::Focus:
      if (focusPhase == FocusPhase::Finished) {
        ring.completionPulse();
      } else if (focusPhase == FocusPhase::Paused) {
        ring.pulse(ui::kAccent);
      } else if (focusPhase == FocusPhase::Running) {
        float frac = focusTotalSec > 0 ? (float)focusRemainingSec / (float)focusTotalSec : 0.0f;
        ring.showProgress(frac, ui::kFocus);
      } else {
        ring.showProgress((float)focusMinutes / 60.0f, ui::kFocus);
      }
      break;

    case AppMode::Volume:
      ring.showVolumeMode(bleVolume.linked(), volumeMuted);
      break;
  }
}

static void render() {
  if (!needsRedraw) return;

  unsigned long now = millis();
  const bool animating = (mode == AppMode::Focus && focusPhase == FocusPhase::Finished);
  if (!animating && now - lastRedrawMs < kMinRedrawMs) return;
  lastRedrawMs = now;
  needsRedraw = false;

  switch (mode) {
    case AppMode::Home:
      ui::drawHome(homeSelection);
      break;
    case AppMode::Focus:
      ui::drawFocus(focusPhase == FocusPhase::Running,
                    focusPhase == FocusPhase::Paused,
                    focusPhase == FocusPhase::Finished,
                    focusRemainingSec,
                    focusTotalSec,
                    focusMinutes);
      break;
    case AppMode::Volume:
      ui::drawVolume(volumeMuted, bleVolume.linkState());
      break;
  }

  presentUi();
}

static void handleEncoder(EncEvent event) {
  if (event == EncEvent::None) return;

  switch (mode) {
    case AppMode::Home:
      handleHomeEncoder(event);
      break;
    case AppMode::Focus:
      handleFocusEncoder(event);
      break;
    case AppMode::Volume:
      handleVolumeEncoder(event);
      break;
  }
}

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println();
  Serial.println("=== CrowPanel Focus Dial boot ===");

  Serial.println("Power rails...");
  initBoardPower();

  Serial.println("Display...");
  if (!initDisplay()) {
    Serial.println("ERROR: UI canvas allocation failed");
  }

  Serial.println("Touch...");
  Wire.setPins(TOUCH_SDA, TOUCH_SCL);
  Wire.begin();
  touch.begin(mode_touch);

  Serial.println("Encoder + LEDs...");
  initEncoderInput(encoder);
  ring.begin();

  Serial.println("Backlight...");
  initBacklight(80);

  Serial.println("Bluetooth...");
  bleVolume.ensureStarted();

  resetFocusSession();
  requestRedraw();
  render();

  Serial.println("UI ready (BLE starts when you open Volume mode)");
}

void loop() {
  encoder.serviceButtonTimeout();
  EncEvent event = encoder.poll();
  handleEncoder(event);

  pollTouch();
  updateFocusTimer();

  if (mode == AppMode::Volume) {
    bleVolume.maintain();
    if (millis() - lastBlePollMs >= 400) {
      lastBlePollMs = millis();
      bool linked = bleVolume.linked();
      if (linked != lastBleLinked) {
        lastBleLinked = linked;
        requestRedraw();
      }
    }
  }

  if (focusPhase == FocusPhase::Paused && mode == AppMode::Focus) {
    static unsigned long lastPulseMs = 0;
    if (millis() - lastPulseMs > 120) {
      lastPulseMs = millis();
      needsRingUpdate = true;
    }
  }

  if (focusPhase == FocusPhase::Finished && mode == AppMode::Focus) {
    needsRingUpdate = true;
    requestRedraw();
  }

  render();
  if (needsRingUpdate) {
    updateRing();
  }

  const bool animating = (mode == AppMode::Focus && focusPhase == FocusPhase::Finished);
  delay(animating ? 1 : 10);
}
