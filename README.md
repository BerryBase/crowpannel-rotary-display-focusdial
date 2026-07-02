# CrowPanel Focus Dial

A real-world demo for the **Elecrow CrowPanel 1.46" HMI Dial** (SKU `DHR551146D`) — a round ESP32-S3 display with rotary knob, touch screen, and RGB ring.

**[Buy the CrowPanel at Berrybase →](https://www.berrybase.de/elecrow-crowpanel-1-46-hmi-esp32-s3-rotary-display-ips-drehgeber-esphome-home-assistant-5v)** · **[Source code on GitHub →](https://github.com/BerryBase/crowpannel-rotary-display-focusdial)**

Two modes in one desk gadget:

| Mode | What it does |
|------|----------------|
| **Focus** | Pomodoro-style work timer — set 5–60 minutes, start/pause with the knob press, progress on screen + LED ring |
| **Volume** | Bluetooth media remote — pair with Mac, PC, or phone and turn the knob to change system volume |

## Hardware

- [CrowPanel 1.46" HMI ESP32 Rotary Display](https://www.elecrow.com/crowpanel-1-46inch-hmi-esp32-rotary-display-360-360-ips-round-touch-knob-screen.html) (`DHR551146D`)
- USB-C cable (included with the board)

## Setup

Pick **PlatformIO in VS Code** (libraries install automatically) or **Arduino IDE**.

### Option A — PlatformIO (VS Code)

Libraries are declared in `platformio.ini` and installed on first build.

#### 1. Install PlatformIO

1. Install [Visual Studio Code](https://code.visualstudio.com/)
2. Install the **PlatformIO IDE** extension (Extensions marketplace → search `PlatformIO IDE`)
3. Open this project folder in VS Code

Or use the CLI:

```bash
brew install platformio   # macOS; see platformio.org for other platforms
```

#### 2. Build, upload, serial monitor

Connect the CrowPanel via USB-C, then in a terminal at the project root:

```bash
pio run                  # compile
pio run -t upload        # flash the board
pio device monitor       # serial log (Ctrl+C to exit)
```

First build downloads the ESP32 toolchain and libraries — it can take a few minutes.

With the PlatformIO extension you also get **Build**, **Upload**, and **Monitor** in the bottom toolbar.

If upload fails, list USB ports and set the port in `platformio.ini`:

```bash
pio device list
```

---

### Option B — Arduino IDE

#### 1. Install Arduino IDE and board package

1. Install [Arduino IDE](https://www.arduino.cc/en/software) (2.x recommended)
2. Open **File → Preferences** and add this board manager URL:
   ```
   https://espressif.github.io/arduino-esp32/package_esp32_dev_index.json
   ```
3. Open **Tools → Board → Boards Manager**, search for **esp32**, and install **esp32 by Espressif** version **2.0.14** (recommended for this board)

#### 2. Board settings

Connect the CrowPanel via USB-C, then under **Tools**:

| Setting | Value |
|---------|-------|
| Board | ESP32S3 Dev Module |
| USB CDC On Boot | **Enabled** |
| PSRAM | **OPI PSRAM** |
| Flash Size | **16MB** |
| Partition Scheme | Default 4MB with spiffs (or Huge APP) |
| Port | Your CrowPanel USB port (e.g. `/dev/cu.usbmodem101` on Mac) |

#### 3. Libraries

Copy these folders from this repo's `lib/` directory into your Arduino `libraries` folder (find it via **Sketch → Include Library → Manage Libraries → ⋮ → Open libraries folder**):

- `LovyanGFX`
- `cst816t`

Install the rest via the IDE:

- **Adafruit NeoPixel** — **Sketch → Include Library → Manage Libraries**, search and install
- **ESP32-BLE-Keyboard** — download the [GitHub ZIP](https://github.com/T-vK/ESP32-BLE-Keyboard/archive/refs/heads/master.zip), then **Sketch → Include Library → Add .ZIP Library**

#### 4. Open and upload

1. Open `focus-dial/focus_dial.ino` in the Arduino IDE
2. Confirm the board settings above
3. Click **Upload**
4. Optional: open **Tools → Serial Monitor** at **115200** baud for debug output

## Controls

### Home screen

- **Rotate knob** — switch between Focus and Volume
- **Press knob** — open selected mode
- **Tap a card** on the touch screen — open that mode directly

### Focus timer

- **Rotate** (while idle) — set duration in 5-minute steps (5–60 min)
- **Press** — start timer
- **Press** (while running) — pause
- **Press** (while paused) — resume
- **Double-press** — return to home
- RGB ring shows remaining time (green); pulses amber when paused or finished

### Volume (Bluetooth)

1. On your computer or phone, open Bluetooth settings
2. Pair with **CrowPanel Dial**
3. **Rotate** — volume up / down (sends BLE media keys)
4. **Press** — mute / unmute
5. **Double-press** — return to home

> The on-screen percentage is a local estimate. macOS and Windows do not report actual system volume back over BLE, so the dial tracks steps from a starting level of 50%.

## Project layout

```
focus-dial/             # Sketch and app headers
├── focus_dial.ino
├── board_pins.h
├── display_driver.h
├── encoder_input.h
├── ring_leds.h
├── ble_volume.h
└── ui_renderer.h
lib/                    # Bundled libraries (LovyanGFX, cst816t)
platformio.ini          # PlatformIO build config
```

## Ideas to extend

- WiFi MQTT / Home Assistant volume for smart speakers
- Short break timer after each focus session
- Play/pause on long-press in volume mode
- Buzzer or haptic pulse when focus session ends (via I2C expansion port)

## References

- [Elecrow Wiki — 1.46" CrowPanel](https://www.elecrow.com/wiki/CrowPanel_1.46-inch-HMI_ESP32_Rotary_Display_360x360_IPS_Round_Touch_Knob_Screen.html)
- [Elecrow GitHub examples](https://github.com/Elecrow-RD/CrowPanel-1.46inch-HMI-ESP32-Rotary-Display)
- [MakerGuides getting started](https://www.makerguides.com/getting-started-with-crowpanel-1-46inch-hmi-esp32-rotary-display/)
