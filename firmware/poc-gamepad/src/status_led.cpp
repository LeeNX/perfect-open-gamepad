// SPDX-FileCopyrightText: 2026 C.Lee Taylor and contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "status_led.h"

#include <Adafruit_NeoPixel.h>

#include "ring_map.h"
#include "settings.h"

#ifndef POC_BOARD_LED_PIN
#define POC_BOARD_LED_PIN 48
#endif
#ifndef POC_RING_PIN
#define POC_RING_PIN 21
#endif
// POC_RING_COUNT comes from settings.h.

namespace {

// Keep brightness low: a full-white 12-LED ring can draw over 0.5 A, and the
// LEDs are bright enough at a fraction of full scale.
// Levels follow the "ledbright" setting; dim is a quarter of it.
uint8_t kLevelOn = 32;
uint8_t kLevelDim = 8;
constexpr uint32_t kUpdateIntervalMs = 20;   // 50 Hz
constexpr int32_t kPointerThreshold = 8000;  // stick deflection before the pointer shows

Adafruit_NeoPixel boardLed(1, POC_BOARD_LED_PIN, NEO_GRB + NEO_KHZ800);
Adafruit_NeoPixel ring(POC_RING_COUNT, POC_RING_PIN, NEO_GRB + NEO_KHZ800);

uint32_t lastUpdateMs = 0;
uint32_t lastBoardColour = 0xFFFFFFFF;
bool overrideOn = false;
uint32_t overrideColour = 0;

bool ringOn = false;
bool ringStarted = false;  // ring.begin() called: the pin is driven
ringmap::Layout ringLayout{POC_RING_COUNT, 0, false};
int ringTestIndex = -1;
uint32_t ringTestColour = 0;
uint32_t ringTestStartMs = 0;

uint32_t linkColour(LinkStatus link, uint8_t level) {
    switch (link) {
        case LinkStatus::Usb: return Adafruit_NeoPixel::Color(0, level, 0);
        case LinkStatus::Ble:
        case LinkStatus::Waiting:
        default: return Adafruit_NeoPixel::Color(0, 0, level);
    }
}

uint32_t white(uint8_t level) { return Adafruit_NeoPixel::Color(level, level, level); }

void updateRing(LinkStatus link, const GamepadState &state, bool blinkOn) {
    bool pressed = state.buttons != 0;
    uint32_t base = (link == LinkStatus::Waiting && !blinkOn) ? 0 : linkColour(link, pressed ? kLevelOn : kLevelDim);
    ring.fill(base);

    int position = ringmap::stickPosition(state.lx, state.ly, POC_RING_COUNT, kPointerThreshold);
    if (position >= 0) ring.setPixelColor(ringmap::indexFor(ringLayout, position), white(kLevelOn));
    ring.show();
}

}  // namespace

void statusLedBegin() {
    boardLed.setPin(settings().ledPin);
    statusLedSetBrightness(settings().ledBright);
    boardLed.begin();
    boardLed.setPixelColor(0, white(kLevelDim));  // boot indicator
    boardLed.show();
    statusLedSetRing(settings().ringOn, settings().ringOff, settings().ringRev);
    if (ringOn) {
        ring.fill(white(kLevelDim));
        ring.show();
    }
}

void statusLedUpdate(LinkStatus link, const GamepadState &state, uint32_t nowMs) {
    if (nowMs - lastUpdateMs < kUpdateIntervalMs) {
        return;
    }
    lastUpdateMs = nowMs;

    bool blinkOn = (nowMs / 500) % 2 == 0;

    uint32_t colour;
    if (overrideOn) {
        colour = overrideColour;
    } else if (state.buttons != 0) {
        colour = white(kLevelOn);
    } else if (link == LinkStatus::Waiting) {
        colour = blinkOn ? linkColour(link, kLevelOn) : 0;
    } else {
        colour = linkColour(link, kLevelOn);
    }
    // Only push to the LED when the colour changes.
    if (colour != lastBoardColour) {
        boardLed.setPixelColor(0, colour);
        boardLed.show();
        lastBoardColour = colour;
    }

    if (!ringOn) return;
    if (ringTestIndex >= 0 && nowMs - ringTestStartMs >= kRingTestMs) ringTestIndex = -1;
    if (overrideOn) {
        ring.fill(overrideColour);
        ring.show();
    } else if (ringTestIndex >= 0) {
        ring.clear();
        ring.setPixelColor(ringTestIndex, ringTestColour);
        ring.show();
    } else {
        updateRing(link, state, blinkOn);
    }
}

uint8_t statusLedBoardPin() { return static_cast<uint8_t>(boardLed.getPin()); }

void statusLedSetBoardPin(uint8_t pin) {
    boardLed.clear();
    boardLed.show();  // turn off whatever is on the old pin
    boardLed.setPin(pin);
    boardLed.begin();
    lastBoardColour = 0xFFFFFFFF;  // force a redraw on the next update
}

void statusLedSetBrightness(uint8_t level) {
    kLevelOn = level ? level : 1;
    kLevelDim = kLevelOn / 4 ? kLevelOn / 4 : 1;
    lastBoardColour = 0xFFFFFFFF;  // force a redraw on the next update
}

void statusLedSetRing(bool on, uint8_t offset, bool reverse) {
    ringLayout.offset = offset % POC_RING_COUNT;
    ringLayout.reverse = reverse;
    if (on && !ringStarted) {
        ring.begin();
        ringStarted = true;
    }
    if (!on && ringOn) {
        ring.clear();
        ring.show();  // leave it dark; the pin stays an output
        ringTestIndex = -1;
    }
    ringOn = on;
}

uint8_t statusLedRingPin() { return POC_RING_PIN; }
uint8_t statusLedRingCount() { return POC_RING_COUNT; }

void statusLedRingTest(uint8_t index, uint8_t r, uint8_t g, uint8_t b) {
    ringTestIndex = index % POC_RING_COUNT;
    ringTestColour = Adafruit_NeoPixel::Color(r, g, b);
    ringTestStartMs = millis();
    lastUpdateMs = millis() - kUpdateIntervalMs;  // show it on the next update
}

void statusLedRingTestOff() { ringTestIndex = -1; }

int statusLedRingTestIndex() {
    if (ringTestIndex >= 0 && millis() - ringTestStartMs >= kRingTestMs) ringTestIndex = -1;
    return ringTestIndex;
}

void statusLedOverride(uint8_t r, uint8_t g, uint8_t b) {
    overrideOn = true;
    overrideColour = Adafruit_NeoPixel::Color(r, g, b);
    lastUpdateMs = millis() - kUpdateIntervalMs;  // show it on the next update
}

void statusLedClearOverride() {
    if (!overrideOn) return;
    overrideOn = false;
    lastBoardColour = 0xFFFFFFFF;  // force a redraw on the next update
}
