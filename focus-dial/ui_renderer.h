#pragma once

#include <Arduino.h>
#include <math.h>
#include "ble_volume.h"
#include "display_driver.h"

namespace ui {

constexpr uint32_t kBg = 0x0B0F14;
constexpr uint32_t kText = 0xE8EDF2;
constexpr uint32_t kMuted = 0x5A6470;
constexpr uint32_t kFocus = 0x3DDC84;
constexpr uint32_t kVolume = 0x4DA3FF;
constexpr uint32_t kAccent = 0xF5A623;
constexpr uint32_t kDanger = 0xFF5C5C;
constexpr uint32_t kTrack = 0x1E2730;

inline void drawProgressBar(int y, float progress, uint32_t color) {
  constexpr int barX = 50;
  constexpr int barW = 260;
  constexpr int barH = 14;
  progress = constrain(progress, 0.0f, 1.0f);

  drawTarget().fillRoundRect(barX, y, barW, barH, 7, kTrack);
  if (progress > 0.0f) {
    int fillW = (int)(barW * progress);
    if (fillW < 4) fillW = 4;
    drawTarget().fillRoundRect(barX, y, fillW, barH, 7, color);
  }
}

inline void drawHeader(const char* title, const char* hint) {
  drawTarget().setTextDatum(top_center);
  drawTarget().setTextColor(kText);
  drawTarget().setFont(&fonts::FreeSans12pt7b);
  drawTarget().drawString(title, SCREEN_CX, 24);
  drawTarget().setFont(&fonts::FreeSans9pt7b);
  drawTarget().setTextColor(kMuted);
  drawTarget().drawString(hint, SCREEN_CX, 52);
}

inline void drawHome(int selected) {
  drawTarget().fillScreen(kBg);

  drawTarget().setTextDatum(top_center);
  drawTarget().setTextColor(kText);
  drawTarget().setFont(&fonts::FreeSansBold12pt7b);
  drawTarget().drawString("CrowPanel Dial", SCREEN_CX, 30);
  drawTarget().setFont(&fonts::FreeSans9pt7b);
  drawTarget().setTextColor(kMuted);
  drawTarget().drawString("Turn to choose  ·  Press to open", SCREEN_CX, 58);

  constexpr int cardY = 128;
  constexpr int cardH = 104;
  constexpr int cardW = 138;
  constexpr int leftX = 34;
  constexpr int rightX = 188;
  constexpr int iconY = cardY + 38;
  constexpr int labelY = cardY + 78;

  auto drawFocusIcon = [&](int cx, int cy, uint32_t color) {
    auto& lcd = drawTarget();
    lcd.drawCircle(cx, cy, 17, color);
    lcd.drawLine(cx, cy, cx, cy - 11, color);
    lcd.drawLine(cx, cy, cx + 9, cy + 5, color);
    lcd.fillCircle(cx, cy, 2, color);
  };

  auto drawVolumeIcon = [&](int cx, int cy, uint32_t color) {
    auto& lcd = drawTarget();
    lcd.fillTriangle(cx - 14, cy - 9, cx - 14, cy + 9, cx - 1, cy, color);
    lcd.drawArc(cx + 2, cy, 14, 12, 300, 60, color);
    lcd.drawArc(cx + 2, cy, 22, 20, 300, 60, color);
  };

  auto drawCard = [&](int x, const char* label, uint32_t accent, bool active, bool isFocus) {
    auto& lcd = drawTarget();
    const int cx = x + cardW / 2;

    if (active) {
      lcd.drawRoundRect(x - 4, cardY - 4, cardW + 8, cardH + 8, 22, accent);
      lcd.fillRoundRect(x, cardY, cardW, cardH, 20, accent);
      if (isFocus) {
        drawFocusIcon(cx, iconY, kBg);
      } else {
        drawVolumeIcon(cx, iconY, kBg);
      }
      lcd.setTextDatum(middle_center);
      lcd.setFont(&fonts::FreeSansBold18pt7b);
      lcd.setTextColor(kBg);
      lcd.drawString(label, cx, labelY);
    } else {
      lcd.fillRoundRect(x, cardY, cardW, cardH, 20, 0x121820);
      lcd.drawRoundRect(x, cardY, cardW, cardH, 20, 0x283240);
      if (isFocus) {
        drawFocusIcon(cx, iconY, accent);
      } else {
        drawVolumeIcon(cx, iconY, accent);
      }
      lcd.setTextDatum(middle_center);
      lcd.setFont(&fonts::FreeSans12pt7b);
      lcd.setTextColor(kText);
      lcd.drawString(label, cx, labelY);
    }
  };

  drawCard(leftX, "Focus", kFocus, selected == 0, true);
  drawCard(rightX, "Volume", kVolume, selected == 1, false);

  const int dotX = selected == 0 ? leftX + cardW / 2 : rightX + cardW / 2;
  drawTarget().fillCircle(dotX, cardY + cardH + 24, 5, selected == 0 ? kFocus : kVolume);
  drawTarget().fillCircle(selected == 0 ? rightX + cardW / 2 : leftX + cardW / 2,
                          cardY + cardH + 24, 5, 0x2A3440);

  drawTarget().setTextDatum(top_center);
  drawTarget().setFont(&fonts::FreeSans9pt7b);
  drawTarget().setTextColor(kMuted);
  drawTarget().drawString("Double-press to go home", SCREEN_CX, 318);
}

inline void formatTime(char* buf, size_t len, int totalSeconds) {
  int mins = totalSeconds / 60;
  int secs = totalSeconds % 60;
  snprintf(buf, len, "%02d:%02d", mins, secs);
}

inline void drawFocusStatus(bool running, bool paused, bool isSetup) {
  auto& lcd = drawTarget();
  lcd.setTextDatum(top_center);
  lcd.setTextColor(0xFFFFFF);

  if (running && !paused) {
    lcd.setFont(&fonts::FreeSansBold18pt7b);
    lcd.drawString("Stay in the", SCREEN_CX, 52);
    lcd.drawString("zone", SCREEN_CX, 80);
  } else if (paused) {
    lcd.setFont(&fonts::FreeSansBold18pt7b);
    lcd.drawString("Paused", SCREEN_CX, 58);
  } else if (isSetup) {
    lcd.setFont(&fonts::FreeSansBold12pt7b);
    lcd.drawString("Set duration,", SCREEN_CX, 54);
    lcd.drawString("then press", SCREEN_CX, 76);
  }
}

inline void drawFocusCompletePulse() {
  constexpr int kMaxR = SCREEN_CX - 3;
  constexpr int kMinR = 2;
  constexpr int kRingW = 6;
  constexpr float kPulseSpeed = 0.0022f;

  const float pulse = 0.5f + 0.5f * sinf(millis() * kPulseSpeed);
  const float radiusF = kMinR + (kMaxR - kMinR) * pulse;
  const int radius = (int)(radiusF + 0.5f);

  auto& lcd = drawTarget();
  lcd.fillScreen(0x000000);

  if (radius <= kRingW) {
    lcd.fillCircle(SCREEN_CX, SCREEN_CY, radius, kFocus);
    return;
  }

  const int outer = radius + kRingW / 2;
  const int inner = radius - kRingW / 2;
  lcd.fillArc(SCREEN_CX, SCREEN_CY, outer, inner, 0.0f, 360.0f, kFocus);
}

inline void drawFocus(bool running, bool paused, bool finished, int remainingSec, int totalSec,
                      int setMinutes) {
  if (finished) {
    drawFocusCompletePulse();
    return;
  }

  drawTarget().fillScreen(kBg);
  const bool isSetup = !running && !paused && remainingSec == totalSec;
  drawFocusStatus(running, paused, isSetup);

  constexpr int kBarY = 210;
  constexpr int kBarH = 14;
  constexpr int kTimerY = 155;
  constexpr int kHint1Y = kBarY + kBarH + 20;
  constexpr int kHint2Y = kHint1Y + 24;

  char timeBuf[16];
  if (running || paused || remainingSec < totalSec) {
    formatTime(timeBuf, sizeof(timeBuf), remainingSec);
  } else {
    snprintf(timeBuf, sizeof(timeBuf), "%d min", setMinutes);
  }

  float progress = totalSec > 0 ? 1.0f - (float)remainingSec / (float)totalSec : 0.0f;
  uint32_t barColor = paused ? kAccent : kFocus;
  if (!running && !paused && remainingSec == totalSec) {
    progress = (float)setMinutes / 60.0f;
  }
  drawProgressBar(kBarY, progress, barColor);

  drawTarget().setTextDatum(middle_center);
  drawTarget().setTextColor(kText);
  drawTarget().setFont(&fonts::FreeMonoBold24pt7b);
  drawTarget().drawString(timeBuf, SCREEN_CX, kTimerY);

  drawTarget().setFont(&fonts::FreeSans9pt7b);
  drawTarget().setTextColor(kMuted);
  if (!running && !paused && remainingSec == totalSec) {
    drawTarget().drawString("Rotate: 1-60 min", SCREEN_CX, kHint1Y);
    drawTarget().drawString("Press to start", SCREEN_CX, kHint2Y);
  } else if (paused) {
    drawTarget().drawString("Press to resume", SCREEN_CX, kHint1Y);
  } else if (running) {
    drawTarget().drawString("Press to pause", SCREEN_CX, kHint1Y);
  }
}

inline void drawVolume(bool muted, BleLinkState link) {
  drawTarget().fillScreen(kBg);

  const char* statusLine = "Starting Bluetooth...";
  if (link == BleLinkState::Linked) {
    statusLine = "Link active — ready";
  } else if (link == BleLinkState::Advertising) {
    statusLine = "Waiting for Mac to connect";
  }
  drawHeader("Volume", statusLine);

  uint32_t dirColor = (link == BleLinkState::Linked) ? (muted ? kDanger : kVolume) : kMuted;

  drawTarget().setTextDatum(middle_center);
  drawTarget().setFont(&fonts::FreeMonoBold24pt7b);
  drawTarget().setTextColor(dirColor);
  drawTarget().drawString("-", 90, SCREEN_CY - 6);
  drawTarget().drawString("+", 270, SCREEN_CY - 6);

  drawTarget().setFont(&fonts::FreeSans9pt7b);
  drawTarget().setTextColor(kMuted);
  drawTarget().drawString("turn left", 90, SCREEN_CY + 34);
  drawTarget().drawString("turn right", 270, SCREEN_CY + 34);

  if (muted) {
    drawTarget().setTextColor(kDanger);
    drawTarget().setFont(&fonts::FreeSans12pt7b);
    drawTarget().drawString("MUTED", SCREEN_CX, SCREEN_CY + 8);
  }

  drawTarget().setFont(&fonts::FreeSans9pt7b);
  if (link == BleLinkState::Linked) {
    drawTarget().setTextColor(kFocus);
    drawTarget().drawString("Press knob: mute", SCREEN_CX, 248);
  } else {
    drawTarget().setTextColor(kMuted);
    drawTarget().drawString("Mac Bluetooth → click CrowPanel", SCREEN_CX, 238);
    drawTarget().setTextColor(kAccent);
    drawTarget().drawString("Paired is not enough — must connect", SCREEN_CX, 258);
  }
  drawTarget().setTextColor(kMuted);
  drawTarget().drawString("Double-press: home", SCREEN_CX, 318);
}

}  // namespace ui
