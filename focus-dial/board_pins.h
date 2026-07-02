#pragma once

// CrowPanel 1.46" HMI (DHR55146D) pin map
// https://www.elecrow.com/wiki/CrowPanel_1.46-inch-HMI_ESP32_Rotary_Display_360x360_IPS_Round_Touch_Knob_Screen.html

#define ENCODER_A_PIN 45
#define ENCODER_B_PIN 42
#define SWITCH_PIN 41

#define SCREEN_BACKLIGHT_PIN 46
#define PIN_DISPLAY_RST 14
#define PIN_POWER_LED 40
#define PIN_LED_POWER_EN 17
#define PIN_UART1_PU 1
#define PIN_UART2_PU 2

#define LED_PIN 48
#define LED_NUM 8

#define TOUCH_SDA 6
#define TOUCH_SCL 7
#define TOUCH_INT 5
#define TOUCH_RST 13

#define SCREEN_W 360
#define SCREEN_H 360
#define SCREEN_CX 180
#define SCREEN_CY 180
