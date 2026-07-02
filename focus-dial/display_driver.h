#pragma once

// Display driver copied from Elecrow RotaryScreen_1_46.h factory example.
#include <LovyanGFX.h>
#include <Arduino.h>
#include "board_pins.h"

class LGFX : public lgfx::LGFX_Device {
  lgfx::Panel_ST77961 _panel_instance;
  lgfx::Bus_SPI _bus_instance;

 public:
  LGFX(void) {
    {
      auto cfg = _bus_instance.config();
      cfg.spi_host = SPI2_HOST;
      cfg.spi_mode = 0;
      cfg.freq_write = 40000000;
      cfg.freq_read = 16000000;
      cfg.spi_3wire = true;
      cfg.use_lock = true;
      cfg.dma_channel = SPI_DMA_CH_AUTO;
      cfg.pin_sclk = 10;
      cfg.pin_mosi = 11;
      cfg.pin_miso = -1;
      cfg.pin_dc = 3;
      _bus_instance.config(cfg);
      _panel_instance.setBus(&_bus_instance);
    }
    {
      auto cfg = _panel_instance.config();
      cfg.pin_cs = 9;
      cfg.pin_rst = 14;
      cfg.pin_busy = -1;
      cfg.memory_width = SCREEN_W;
      cfg.memory_height = SCREEN_H;
      cfg.panel_width = SCREEN_W;
      cfg.panel_height = SCREEN_H;
      cfg.offset_x = 0;
      cfg.offset_y = 0;
      cfg.offset_rotation = 0;
      cfg.dummy_read_pixel = 8;
      cfg.dummy_read_bits = 1;
      cfg.readable = false;
      cfg.invert = false;
      cfg.rgb_order = true;
      cfg.dlen_16bit = false;
      cfg.bus_shared = false;
      _panel_instance.config(cfg);
    }
    setPanel(&_panel_instance);
  }
};

extern LGFX gfx;
extern lgfx::LGFX_Sprite uiCanvas;

inline lgfx::LGFX_Sprite& drawTarget() { return uiCanvas; }

inline void initBoardPower() {
  pinMode(PIN_DISPLAY_RST, OUTPUT);
  digitalWrite(PIN_DISPLAY_RST, HIGH);
  delay(10);
  digitalWrite(PIN_DISPLAY_RST, LOW);
  delay(10);
  digitalWrite(PIN_DISPLAY_RST, HIGH);

  pinMode(PIN_POWER_LED, OUTPUT);
  digitalWrite(PIN_POWER_LED, LOW);

  pinMode(PIN_UART1_PU, OUTPUT);
  digitalWrite(PIN_UART1_PU, HIGH);
  pinMode(PIN_UART2_PU, OUTPUT);
  digitalWrite(PIN_UART2_PU, HIGH);

  pinMode(PIN_LED_POWER_EN, OUTPUT);
  digitalWrite(PIN_LED_POWER_EN, HIGH);
}

inline void initBacklight(uint8_t percent = 75) {
  constexpr int kPwmChannel = 0;
  constexpr int kPwmFreq = 5000;
  constexpr int kPwmResolution = 8;

  ledcSetup(kPwmChannel, kPwmFreq, kPwmResolution);
  ledcAttachPin(SCREEN_BACKLIGHT_PIN, kPwmChannel);
  int duty = map(constrain(percent, 5, 100), 0, 100, 0, 255);
  ledcWrite(kPwmChannel, duty);
}

inline bool initDisplay() {
  gfx.init();
  gfx.fillScreen(TFT_BLACK);

  uiCanvas.setColorDepth(16);
  uiCanvas.setPsram(true);
  if (!uiCanvas.createSprite(SCREEN_W, SCREEN_H)) {
    return false;
  }
  uiCanvas.fillScreen(TFT_BLACK);
  uiCanvas.pushSprite(0, 0);
  return true;
}

inline void presentUi() {
  uiCanvas.pushSprite(0, 0);
}
