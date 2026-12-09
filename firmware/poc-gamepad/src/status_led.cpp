// SPDX-FileCopyrightText: 2026 C.Lee Taylor and contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "status_led.h"

#include <Adafruit_NeoPixel.h>
#include <math.h>

#include "settings.h"

#ifndef POC_BOARD_LED_PIN
#define POC_BOARD_LED_PIN 48
#endif
#ifndef POC_RING_ENABLED
#define POC_RING_ENABLED 0
#endif
#ifndef POC_RING_PIN
#define POC_RING_PIN 21
#endif
#ifndef POC_RING_COUNT
#define POC_RING_COUNT 12
#endif
#ifndef POC_RING_OFFSET
#define POC_RING_OFFSET 0  // ring LED index that points "up"
#endif

namespace {

// Keep brightness low: a full-white 12-LED ring can draw over 0.5 A, and the
// LEDs are bright enough at a fraction of full scale.
// Levels follow the "ledbright" setting; dim is a quarter of it.
uint8_t kLevelOn = 32;
uint8_t kLevelDim = 8;
constexpr uint32_t kUpdateIntervalMs = 20;  // 50 Hz

Adafruit_NeoPixel boardLed(1, POC_BOARD_LED_PIN, NEO_GRB + NEO_KHZ800);
#if POC_RING_ENABLED
Adafruit_NeoPixel ring(POC_RING_COUNT, POC_RING_PIN, NEO_GRB + NEO_KHZ800);
#endif

uint32_t lastUpdateMs = 0;
uint32_t lastBoardColour = 0xFFFFFFFF;
bool overrideOn = false;
uint32_t overrideColour = 0;

uint32_t linkColour(LinkStatus link, uint8_t level) {
    switch (link) {
        case LinkStatus::Usb: return Adafruit_NeoPixel::Color(0, level, 0);
        case LinkStatus::Ble:
        case LinkStatus::Waiting:
        default: return Adafruit_NeoPixel::Color(0, 0, level);
    }
}

uint32_t white(uint8_t level) { return Adafruit_NeoPixel::Color(level, level, level); }

#if POC_RING_ENABLED
void updateRing(LinkStatus link, const GamepadState &state, bool blinkOn) {
    bool pressed = state.buttons != 0;
    uint32_t base = (link == LinkStatus::Waiting && !blinkOn) ? 0 : linkColour(link, pressed ? kLevelOn : kLevelDim);
    ring.fill(base);

    // Stick pointer: only when clearly deflected.
    long mag2 = static_cast<long>(state.lx) * state.lx + static_cast<long>(state.ly) * state.ly;
    constexpr long kThreshold = 8000;
    if (mag2 > kThreshold * kThreshold) {
        // HID Y is positive downwards; angle 0 = up, increasing clockwise.
        float angle = atan2f(static_cast<float>(state.lx), static_cast<float>(-state.ly));
        if (angle < 0) angle += 2.0f * static_cast<float>(M_PI);
        int index = static_cast<int>(lroundf(angle / (2.0f * static_cast<float>(M_PI)) * POC_RING_COUNT));
        index = (index + POC_RING_OFFSET) % POC_RING_COUNT;
        ring.setPixelColor(index, white(kLevelOn));
    }
    ring.show();
}
#endif

}  // namespace

void statusLedBegin() {
    boardLed.setPin(settings().ledPin);
    statusLedSetBrightness(settings().ledBright);
    boardLed.begin();
    boardLed.setPixelColor(0, white(kLevelDim));  // boot indicator
    boardLed.show();
#if POC_RING_ENABLED
    ring.begin();
    ring.fill(white(kLevelDim));
    ring.show();
#endif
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

#if POC_RING_ENABLED
    if (overrideOn) {
        ring.fill(overrideColour);
        ring.show();
    } else {
        updateRing(link, state, blinkOn);
    }
#endif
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
