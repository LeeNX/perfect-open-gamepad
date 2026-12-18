// SPDX-FileCopyrightText: 2026 C.Lee Taylor and contributors
// SPDX-License-Identifier: GPL-3.0-or-later

// TMR stick bench firmware, ESP32-C3 (docs/tmr-stick-bench.md, "First rig").
//
// Reads three analog voltages and the push button, and prints them over USB:
//   GPIO4  the stick's supply (the "rail"), through 1 kOhm
//   GPIO0  X (blue sensor S)
//   GPIO1  Y (green sensor S)
//   GPIO5  push button to GND (internal pull-up)
//
// Every 200 ms, one line in fixed-width columns, under a header repeated
// every 20 lines (rail, x and y in mV):
//      rail      x      y      nx      ny  btn
//      1502    801    790   0.533   0.526    0
// Every 2 s, a summary of the last 2 s (spread = max - min, the noise at rest)
// and the travel seen since the last reset (min..max, for the ends of travel).
// Hold the button 2 s to reset the travel. Lines starting with '#' are notes.
//
// nx and ny are the axis divided by the rail: they don't change with the supply.
// The pins are only ever inputs, so it's safe to flash with anything connected.

#include <Arduino.h>
#include <inttypes.h>

namespace {

constexpr int PIN_X = 0;
constexpr int PIN_Y = 1;
constexpr int PIN_RAIL = 4;
constexpr int PIN_BTN = 5;

constexpr uint32_t LINE_MS = 200;
constexpr uint32_t SUMMARY_MS = 2000;
constexpr uint32_t RESET_HOLD_MS = 2000;
constexpr uint32_t DEBOUNCE_MS = 20;
constexpr int READS = 16;         // per channel, interleaved, averaged
constexpr int HEADER_EVERY = 20;  // lines between repeats of the column header

// Rail limits, in mV. Above RAIL_HIGH the stick may be at risk (ground rules:
// nothing above 1.9 V). Below RAIL_NONE, take it that nothing is connected to
// GPIO4: an unconnected pin floats at a few hundred mV.
constexpr uint32_t RAIL_HIGH = 1900;
constexpr uint32_t RAIL_LOW = 1400;  // a fresh AAA cell or the divider both read above this
constexpr uint32_t RAIL_NONE = 1000;

struct Range {
    uint32_t lo = UINT32_MAX, hi = 0;
    uint64_t sum = 0;
    uint32_t n = 0;
    void add(uint32_t v) {
        lo = v < lo ? v : lo;
        hi = v > hi ? v : hi;
        sum += v;
        n++;
    }
    uint32_t mean() const { return n ? static_cast<uint32_t>(sum / n) : 0; }
    uint32_t spread() const { return n ? hi - lo : 0; }
    void clear() { *this = Range(); }
};

struct Sample {
    uint32_t rail, x, y;  // mV
};

Range win_rail, win_x, win_y;  // the last SUMMARY_MS
Range trav_x, trav_y;          // since the last reset
float trav_nx_lo = 2, trav_nx_hi = -1, trav_ny_lo = 2, trav_ny_hi = -1;

bool btn_down = false;
bool btn_raw_last = false;
uint32_t btn_changed_ms = 0, btn_down_ms = 0;
bool reset_done = false;

Sample read_sample() {
    uint32_t rail = 0, x = 0, y = 0;
    for (int i = 0; i < READS; i++) {  // close together, so all three see the same supply
        rail += analogReadMilliVolts(PIN_RAIL);
        x += analogReadMilliVolts(PIN_X);
        y += analogReadMilliVolts(PIN_Y);
    }
    return {rail / READS, x / READS, y / READS};
}

void reset_travel() {
    trav_x.clear();
    trav_y.clear();
    trav_nx_lo = trav_ny_lo = 2;
    trav_nx_hi = trav_ny_hi = -1;
}

const char *rail_note(uint32_t rail) {
    if (rail > RAIL_HIGH) return "  !! RAIL HIGH: unplug and check the supply";
    if (rail < RAIL_NONE) return "  (no rail on GPIO4: unconnected pins read noise)";
    if (rail < RAIL_LOW) return "  (rail low)";
    return "";
}

void update_button(uint32_t now) {
    bool raw = digitalRead(PIN_BTN) == LOW;
    if (raw != btn_raw_last) {
        btn_raw_last = raw;
        btn_changed_ms = now;
    }
    if (raw != btn_down && now - btn_changed_ms >= DEBOUNCE_MS) {
        btn_down = raw;
        if (btn_down) {
            btn_down_ms = now;
            reset_done = false;
            Serial.println("# button pressed");
        } else {
            Serial.println("# button released");
        }
    }
    if (btn_down && !reset_done && now - btn_down_ms >= RESET_HOLD_MS) {
        reset_done = true;
        reset_travel();
        Serial.println("# travel reset (button held 2 s)");
    }
}

void print_summary() {
    Serial.printf("# last 2 s  mean/spread mV   rail %4" PRIu32 "/%-4" PRIu32 "  x %4" PRIu32 "/%-4" PRIu32
                  "  y %4" PRIu32 "/%-4" PRIu32 "\n",
                  win_rail.mean(), win_rail.spread(), win_x.mean(), win_x.spread(), win_y.mean(), win_y.spread());
    if (trav_x.n) {
        Serial.printf("# travel     min..max mV      x %4" PRIu32 "..%-4" PRIu32 " (nx %5.3f..%5.3f)  y %4" PRIu32
                      "..%-4" PRIu32 " (ny %5.3f..%5.3f)\n",
                      trav_x.lo, trav_x.hi, trav_nx_lo, trav_nx_hi, trav_y.lo, trav_y.hi, trav_ny_lo, trav_ny_hi);
    }
    win_rail.clear();
    win_x.clear();
    win_y.clear();
}

}  // namespace

void setup() {
    Serial.begin(115200);
    analogReadResolution(12);
    analogSetAttenuation(ADC_11db);  // the C3's widest range, about 0-2.5 V
    pinMode(PIN_BTN, INPUT_PULLUP);
    delay(1500);  // time for the USB serial port to open on the computer
    Serial.println();
    Serial.println("# TMR stick bench, ESP32-C3: rail GPIO4, X GPIO0, Y GPIO1, button GPIO5");
    Serial.printf("# rail limits: high above %" PRIu32 " mV, low below %" PRIu32 " mV\n", RAIL_HIGH, RAIL_LOW);
    Serial.println("# hold the button 2 s to reset the travel");
}

void loop() {
    static uint32_t last_line = 0, last_summary = 0;
    uint32_t now = millis();
    update_button(now);

    if (now - last_line >= LINE_MS) {
        static int lines = 0;
        last_line = now;
        if (lines++ % HEADER_EVERY == 0) Serial.println("    rail      x      y      nx      ny  btn");
        Sample s = read_sample();
        win_rail.add(s.rail);
        win_x.add(s.x);
        win_y.add(s.y);
        if (s.rail >= RAIL_NONE) {
            float nx = static_cast<float>(s.x) / s.rail;
            float ny = static_cast<float>(s.y) / s.rail;
            trav_x.add(s.x);
            trav_y.add(s.y);
            trav_nx_lo = nx < trav_nx_lo ? nx : trav_nx_lo;
            trav_nx_hi = nx > trav_nx_hi ? nx : trav_nx_hi;
            trav_ny_lo = ny < trav_ny_lo ? ny : trav_ny_lo;
            trav_ny_hi = ny > trav_ny_hi ? ny : trav_ny_hi;
            Serial.printf("%8" PRIu32 "%7" PRIu32 "%7" PRIu32 "%8.3f%8.3f%5d%s\n", s.rail, s.x, s.y, nx, ny,
                          btn_down ? 1 : 0, rail_note(s.rail));
        } else {
            Serial.printf("%8" PRIu32 "%7" PRIu32 "%7" PRIu32 "%8s%8s%5d%s\n", s.rail, s.x, s.y, "-", "-",
                          btn_down ? 1 : 0, rail_note(s.rail));
        }
    }

    if (now - last_summary >= SUMMARY_MS) {
        last_summary = now;
        print_summary();
    }
}
