#include "inputs.h"

#include <Arduino.h>

#include "settings.h"

#ifndef POC_STICK_ENABLED
#define POC_STICK_ENABLED 0
#endif

namespace {

constexpr uint8_t kButtonPins[kButtonCount] = {0, 11, 12, 13, 14};

#if POC_STICK_ENABLED
constexpr uint8_t kStickXPin = 1;
constexpr uint8_t kStickYPin = 2;
constexpr int kAdcMax = 4095;      // 12-bit
constexpr int kCalSamples = 64;

int centreX = kAdcMax / 2;
int centreY = kAdcMax / 2;

int averageRead(uint8_t pin, int samples) {
    long sum = 0;
    for (int i = 0; i < samples; ++i) {
        sum += analogRead(pin);
    }
    return static_cast<int>(sum / samples);
}

// Map a raw reading to -32767..32767 around a captured centre, so an
// off-centre module still reaches full range in both directions.
int16_t scaleAxis(int raw, int centre) {
    const int kDeadZone = settings().deadzone;  // raw ADC counts around centre
    int delta = raw - centre;
    if (abs(delta) <= kDeadZone) {
        return 0;
    }
    long span = delta > 0 ? (kAdcMax - centre - kDeadZone) : (centre - kDeadZone);
    if (span <= 0) {
        return 0;
    }
    long mag = (static_cast<long>(abs(delta) - kDeadZone) * 32767) / span;
    if (mag > 32767) {
        mag = 32767;
    }
    return static_cast<int16_t>(delta > 0 ? mag : -mag);
}
#endif

}  // namespace

void inputsBegin() {
    for (uint8_t pin : kButtonPins) {
        pinMode(pin, INPUT_PULLUP);
    }
#if POC_STICK_ENABLED
    analogReadResolution(12);
    centreX = averageRead(kStickXPin, kCalSamples);
    centreY = averageRead(kStickYPin, kCalSamples);
    Serial.printf("# stick centre captured: X=%d Y=%d\n", centreX, centreY);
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

#if POC_STICK_ENABLED
    state.lx = scaleAxis(averageRead(kStickXPin, 4), centreX);
    state.ly = scaleAxis(averageRead(kStickYPin, 4), centreY);
#else
    state.lx = 0;
    state.ly = 0;
#endif
}
