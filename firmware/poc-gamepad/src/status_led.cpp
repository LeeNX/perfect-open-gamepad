// SPDX-FileCopyrightText: 2026 C.Lee Taylor and contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "status_led.h"

#include <Adafruit_NeoPixel.h>

#include "ble_output.h"
#include "board.h"
#include "fw_update.h"
#include "ring_map.h"
// POC_RING_COUNT comes from settings.h.

namespace {

// Keep brightness low: a full-white 12-LED ring can draw over 0.5 A, and the
// LEDs are bright enough at a fraction of full scale.
// Levels follow the "ledbright" setting; dim is a quarter of it.
uint8_t kLevelOn = 32;
uint8_t kLevelDim = 8;
constexpr uint32_t kUpdateIntervalMs = 20;   // 50 Hz
constexpr int32_t kPointerThreshold = 8000;  // stick deflection before the pointer shows

#if POC_BOARD_LED_RGB
// The board's addressable RGB LED.
Adafruit_NeoPixel boardLed(1, POC_BOARD_LED_PIN, NEO_GRB + NEO_KHZ800);
void boardLedBegin(uint8_t pin) {
    boardLed.setPin(pin);
    boardLed.begin();
}
void boardLedWrite(uint32_t colour) {
    boardLed.setPixelColor(0, colour);
    boardLed.show();
}
uint8_t boardLedPin() { return static_cast<uint8_t>(boardLed.getPin()); }
#else
// A plain LED: on for any colour, off for black.
uint8_t plainLedPin = POC_BOARD_LED_PIN;
void boardLedWrite(uint32_t colour) {
    bool on = colour != 0;
    digitalWrite(plainLedPin, (on != (POC_BOARD_LED_ACTIVE_LOW != 0)) ? HIGH : LOW);
}
void boardLedBegin(uint8_t pin) {
    plainLedPin = pin;
    pinMode(pin, OUTPUT);
}
uint8_t boardLedPin() { return plainLedPin; }
#endif

Adafruit_NeoPixel ring(POC_RING_COUNT, POC_RING_PIN, NEO_GRB + NEO_KHZ800);

uint32_t lastUpdateMs = 0;
uint32_t lastBoardColour = 0xFFFFFFFF;
bool overrideOn = false;
uint32_t overrideColour = 0;

bool ringOn = false;
bool ringStarted = false;  // ring.begin() called: the pin is driven
ringmap::Layout ringLayout{POC_RING_COUNT, 0, false};
RingMode ringMode = RingMode::Status;
uint8_t player = 0;
bool playerChanged = false;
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

void showStatus(LinkStatus link, const GamepadState &state, bool blinkOn) {
    bool pressed = state.buttons != 0;
    uint32_t base = (link == LinkStatus::Waiting && !blinkOn) ? 0 : linkColour(link, pressed ? kLevelOn : kLevelDim);
    ring.fill(base);

    int position = ringmap::stickPosition(state.lx, state.ly, POC_RING_COUNT, kPointerThreshold);
    if (position >= 0) ring.setPixelColor(ringmap::indexFor(ringLayout, position), white(kLevelOn));
}

void showSignal(bool blinkOn) {
    ring.clear();
    int rssi = bleOutputWeakestRssi();
    int lit = ringmap::signalLeds(rssi, POC_RING_COUNT);
    if (lit == 0) {
        if (blinkOn) ring.setPixelColor(ringmap::indexFor(ringLayout, 0), Adafruit_NeoPixel::Color(kLevelOn, 0, 0));
        return;
    }
    uint32_t colour;
    switch (ringmap::signalBand(rssi)) {
        case 0: colour = Adafruit_NeoPixel::Color(0, kLevelOn, 0); break;
        case 1: colour = Adafruit_NeoPixel::Color(kLevelOn, kLevelOn / 2, 0); break;
        default: colour = Adafruit_NeoPixel::Color(kLevelOn, 0, 0); break;
    }
    for (int p = 0; p < lit; ++p) ring.setPixelColor(ringmap::indexFor(ringLayout, p), colour);
}

void showPlayer(LinkStatus link) {
    ring.clear();
    if (player == 0) {
        ring.setPixelColor(ringmap::indexFor(ringLayout, 0), linkColour(link, kLevelDim));
        return;
    }
    for (int p = 0; p < POC_RING_COUNT; ++p) {
        if (ringmap::playerLit(p, POC_RING_COUNT, player))
            ring.setPixelColor(ringmap::indexFor(ringLayout, p), white(kLevelOn));
    }
}

// Firmware updates, in every ring mode: returns true when it drew something.
//   receiving : blue arc filling with progress, a white LED running round
//   ready     : all green until the restart
//   failed    : red, blinking, for 3 s
//   on trial  : amber arc filling as the trial runs, a slower amber runner
//   kept      : green for 2 s
//   rolled back: alternate LEDs red for 5 s
constexpr uint32_t kRunnerStepMs = 80;  // update runner: one LED step
uint32_t completeSinceMs = 0;           // when the update's last byte arrived (0: not yet)

bool showFirmware(uint32_t nowMs, bool blinkOn) {
    const uint8_t n = POC_RING_COUNT;
    auto at = [](int position) { return ringmap::indexFor(ringLayout, position); };
    uint32_t eventMs = 0;
    FwEvent event = fwLastEvent(eventMs);
    uint32_t since = nowMs - eventMs;
    ring.clear();
    if (otaReceiving()) {
        // Green over the COM serial port, blue over Bluetooth. A white runner
        // while data arrives; once it is all in (checking, then OTA END), one
        // last lap and then a full ring, so it doesn't look stuck.
        uint32_t arc =
            otaOverBluetooth() ? Adafruit_NeoPixel::Color(0, 0, kLevelOn) : Adafruit_NeoPixel::Color(0, kLevelOn, 0);
        bool complete = otaPosition() >= otaTotal();
        if (!complete) {
            completeSinceMs = 0;
        } else if (completeSinceMs == 0) {
            completeSinceMs = nowMs | 1;
        }
        int lit = ringmap::progressLeds(otaPosition(), otaTotal(), n);
        for (int p = 0; p < lit; ++p) ring.setPixelColor(at(p), arc);
        int runner = complete ? ringmap::finalLapPosition(nowMs - completeSinceMs, kRunnerStepMs, n)
                              : ringmap::runnerPosition(nowMs, kRunnerStepMs, n);
        if (runner >= 0) ring.setPixelColor(at(runner), white(kLevelOn));
        return true;
    }
    completeSinceMs = 0;
    if (event == FwEvent::Ready) {
        ring.fill(Adafruit_NeoPixel::Color(0, kLevelOn, 0));
        return true;
    }
    if (event == FwEvent::Failed && since < 3000) {
        if (blinkOn) ring.fill(Adafruit_NeoPixel::Color(kLevelOn, 0, 0));
        return true;
    }
    if (event == FwEvent::RolledBack && since < 5000) {
        for (int p = 0; p < n; p += 2) ring.setPixelColor(at(p), Adafruit_NeoPixel::Color(kLevelOn, 0, 0));
        return true;
    }
    if (fwOnTrial()) {
        uint32_t amberDim = Adafruit_NeoPixel::Color(kLevelDim, kLevelDim / 2, 0);
        int lit = ringmap::progressLeds(kTrialMs - fwTrialLeftMs(nowMs), kTrialMs, n);
        for (int p = 0; p < lit; ++p) ring.setPixelColor(at(p), amberDim);
        ring.setPixelColor(at(ringmap::runnerPosition(nowMs, 150, n)),
                           Adafruit_NeoPixel::Color(kLevelOn, kLevelOn / 2, 0));
        return true;
    }
    if (event == FwEvent::Kept && since < 2000) {
        ring.fill(Adafruit_NeoPixel::Color(0, kLevelOn, 0));
        return true;
    }
    return false;
}

void updateRing(LinkStatus link, const GamepadState &state, bool blinkOn) {
    if (showFirmware(millis(), blinkOn)) {
        ring.show();
        return;
    }
    switch (ringMode) {
        case RingMode::Signal: showSignal(blinkOn); break;
        case RingMode::Player: showPlayer(link); break;
        case RingMode::Off: ring.clear(); break;
        default: showStatus(link, state, blinkOn); break;
    }
    ring.show();
}

}  // namespace

void statusLedBegin() {
    statusLedSetBrightness(settings().ledBright);
    boardLedBegin(settings().ledPin);
    boardLedWrite(white(kLevelDim));  // boot indicator
    statusLedSetRing(settings().ringOn, settings().ringOff, settings().ringRev);
    statusLedSetRingMode(settings().ringMode);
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
#if !POC_BOARD_LED_RGB
    // A plain LED is already on while connected: a press turns it off instead.
    if (!overrideOn && state.buttons != 0 && link != LinkStatus::Waiting) colour = 0;
#endif
    // Only push to the LED when the colour changes.
    if (colour != lastBoardColour) {
        boardLedWrite(colour);
        lastBoardColour = colour;
    }

    if (!ringOn) return;
    if (ringTestIndex >= 0 && nowMs - ringTestStartMs >= kRingTestMs) ringTestIndex = -1;
    if (overrideOn) {
        ring.fill(overrideColour);
        ring.show();
    } else if (ringTestIndex >= 0 && !otaReceiving()) {
        ring.clear();
        ring.setPixelColor(ringTestIndex, ringTestColour);
        ring.show();
    } else {
        updateRing(link, state, blinkOn);
    }
}

uint8_t statusLedBoardPin() { return boardLedPin(); }

void statusLedSetBoardPin(uint8_t pin) {
    boardLedWrite(0);  // turn off whatever is on the old pin
    boardLedBegin(pin);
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

void statusLedSetRingMode(RingMode mode) { ringMode = mode; }

void statusLedShowNow() {
    lastUpdateMs = millis() - kUpdateIntervalMs;
    if (ringOn && !overrideOn && showFirmware(millis(), true)) ring.show();
}

void statusLedSetPlayer(uint8_t n) {
    player = n;
    playerChanged = true;
}
uint8_t statusLedPlayer() { return player; }
bool statusLedPlayerChanged() {
    bool was = playerChanged;
    playerChanged = false;
    return was;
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
