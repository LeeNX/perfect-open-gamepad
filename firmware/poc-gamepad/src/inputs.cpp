// SPDX-FileCopyrightText: 2026 C.Lee Taylor and contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "inputs.h"

#include <Arduino.h>

#include "board.h"
#include "print_fmt.h"
#include "settings.h"
#include "stick_cal.h"

#ifndef POC_STICK_ENABLED
#define POC_STICK_ENABLED 0
#endif

namespace {

constexpr uint8_t kButtonPins[kButtonCount] = POC_BUTTON_PINS;

constexpr uint8_t kStickXPin = POC_STICK_X_PIN;
constexpr uint8_t kStickYPin = POC_STICK_Y_PIN;
constexpr int kOversample = 4;
constexpr int kCentreSamples = 64;

RawSource source = POC_STICK_ENABLED ? RawSource::Adc : RawSource::None;
int32_t injectX = 2048;
int32_t injectY = 2048;
int32_t lastRawX = 2048;
int32_t lastRawY = 2048;

bool rangeActive = false;
int32_t rangeMinX = 0, rangeMaxX = 0, rangeMinY = 0, rangeMaxY = 0;

int32_t averageRead(uint8_t pin, int samples) {
    long sum = 0;
    for (int i = 0; i < samples; ++i) sum += analogRead(pin);
    return static_cast<int32_t>(sum / samples);
}

// One raw reading from the current source. False if there is no stick.
bool readRaw(int32_t &x, int32_t &y, int samples) {
    switch (source) {
        case RawSource::Adc:
            x = averageRead(kStickXPin, samples);
            y = averageRead(kStickYPin, samples);
            return true;
        case RawSource::Inject:
            x = injectX;
            y = injectY;
            return true;
        default: return false;
    }
}

}  // namespace

void inputsBegin() {
    for (uint8_t pin : kButtonPins) {
        pinMode(pin, INPUT_PULLUP);
    }
#if POC_STICK_ENABLED
    analogReadResolution(12);
    // Without a stored calibration, take the centre now (stick at rest), with
    // the full ADC range. CAL CENTRE / CAL RANGE replace this guess.
    if (!settings().calValid) {
        int32_t x = averageRead(kStickXPin, kCentreSamples);
        int32_t y = averageRead(kStickYPin, kCentreSamples);
        settingsSetBootCentre(x, y);
        printTo(Serial, "# stick centre captured at boot: X=%ld Y=%ld\n", static_cast<long>(x), static_cast<long>(y));
    }
#endif
}

void inputsRead(GamepadState &state) {
    uint32_t buttons = 0;
    for (uint8_t i = 0; i < kButtonCount; ++i) {
        if (digitalRead(kButtonPins[i]) == LOW) {
            buttons |= (1UL << i);
        }
    }
    state.buttons = buttons;

    int32_t rx, ry;
    if (readRaw(rx, ry, kOversample)) {
        lastRawX = rx;
        lastRawY = ry;
        if (rangeActive) {
            if (rx < rangeMinX) rangeMinX = rx;
            if (rx > rangeMaxX) rangeMaxX = rx;
            if (ry < rangeMinY) rangeMinY = ry;
            if (ry > rangeMaxY) rangeMaxY = ry;
        }
        stickcal::Output o = stickcal::apply(rx, ry, settings().stick);
        state.lx = o.x;
        state.ly = o.y;
    } else {
        state.lx = 0;
        state.ly = 0;
    }
}

RawSource inputsRawSource() { return source; }

void inputsLastRaw(int32_t &x, int32_t &y) {
    x = lastRawX;
    y = lastRawY;
}

void inputsInject(int32_t x, int32_t y) {
    injectX = x;
    injectY = y;
    source = RawSource::Inject;
}

void inputsInjectOff() { source = POC_STICK_ENABLED ? RawSource::Adc : RawSource::None; }

CalResult inputsCalCentre() {
    int32_t x, y;
    if (!readRaw(x, y, kCentreSamples)) return CalResult::NoStick;
    stickcal::AxisCal cx = settings().stick.x;
    stickcal::AxisCal cy = settings().stick.y;
    cx.centre = x;
    cy.centre = y;
    if (!stickcal::axisValid(cx) || !stickcal::axisValid(cy)) return CalResult::BadRange;
    settingsSetCalibration(cx, cy);
    return CalResult::Ok;
}

CalResult inputsCalRangeStart() {
    int32_t x, y;
    if (!readRaw(x, y, kOversample)) return CalResult::NoStick;
    rangeMinX = rangeMaxX = x;
    rangeMinY = rangeMaxY = y;
    rangeActive = true;
    return CalResult::Ok;
}

CalResult inputsCalRangeStop() {
    if (!rangeActive) return CalResult::NotActive;
    rangeActive = false;
    stickcal::AxisCal cx = settings().stick.x;
    stickcal::AxisCal cy = settings().stick.y;
    cx.min = rangeMinX;
    cx.max = rangeMaxX;
    cy.min = rangeMinY;
    cy.max = rangeMaxY;
    if (!stickcal::axisValid(cx) || !stickcal::axisValid(cy)) return CalResult::BadRange;
    settingsSetCalibration(cx, cy);
    return CalResult::Ok;
}

void inputsCalRangeCancel() { rangeActive = false; }

bool inputsCalRangeActive() { return rangeActive; }

void inputsCalRangeSoFar(int32_t &minX, int32_t &maxX, int32_t &minY, int32_t &maxY) {
    minX = rangeMinX;
    maxX = rangeMaxX;
    minY = rangeMinY;
    maxY = rangeMaxY;
}
