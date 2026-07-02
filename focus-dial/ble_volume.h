#pragma once

#include <BleKeyboard.h>
#include <Arduino.h>

#if defined(USE_NIMBLE)
#include <NimBLEDevice.h>
#endif

enum class BleLinkState : uint8_t {
  Off,
  Advertising,
  Linked,
};

class BleVolume {
 public:
  void ensureStarted() {
    if (started_) return;

    Serial.println("Starting BLE HID (CrowPanel)...");
    ble_.setDelay(25);
    ble_.set_vendor_id(0x05ac);
    ble_.set_product_id(0x820a);
    ble_.begin();
    started_ = true;
    linkState_ = BleLinkState::Advertising;
    Serial.println("BLE advertising as CrowPanel");
  }

  bool started() const { return started_; }

  BleLinkState linkState() {
    if (!started_) return BleLinkState::Off;
    if (ble_.isConnected()) {
      linkState_ = BleLinkState::Linked;
    } else if (linkState_ == BleLinkState::Linked) {
      linkState_ = BleLinkState::Advertising;
      Serial.println("BLE link lost — reconnect in Mac Bluetooth");
    }
    return linkState_;
  }

  bool linked() { return linkState() == BleLinkState::Linked; }

  void maintain() {
    if (!started_) return;

#if defined(USE_NIMBLE)
    if (!ble_.isConnected()) {
      auto* adv = NimBLEDevice::getAdvertising();
      if (adv && !adv->isAdvertising()) {
        adv->start();
      }
      if (linkState_ == BleLinkState::Linked) {
        linkState_ = BleLinkState::Advertising;
      }
    }
#endif
  }

  void volumeUp(int steps = 1) {
    for (int i = 0; i < steps; i++) {
      tapMediaKey(KEY_MEDIA_VOLUME_UP);
    }
  }

  void volumeDown(int steps = 1) {
    for (int i = 0; i < steps; i++) {
      tapMediaKey(KEY_MEDIA_VOLUME_DOWN);
    }
  }

  void toggleMute() { tapMediaKey(KEY_MEDIA_MUTE); }

  void playPause() { tapMediaKey(KEY_MEDIA_PLAY_PAUSE); }

 private:
  bool started_ = false;
  BleLinkState linkState_ = BleLinkState::Off;
  BleKeyboard ble_{"CrowPanel", "Berrybase", 100};

  void tapMediaKey(const MediaKeyReport key) {
    ensureStarted();
    maintain();

    if (!ble_.isConnected()) {
      Serial.println("BLE volume: no active link (in Mac Bluetooth, click CrowPanel to connect)");
      linkState_ = BleLinkState::Advertising;
      return;
    }

    linkState_ = BleLinkState::Linked;
    ble_.press(key);
    delay(50);
    ble_.release(key);
    delay(30);
    ble_.releaseAll();
  }
};
