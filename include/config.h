#pragma once

// ── I2C (Accelerometer + OLED) ────────────────────────────────────────────────
#define IMU_SDA     21
#define IMU_SCL     22

// ── Encoder 1 — Pointer finger ────────────────────────────────────────────────
// KY-040: CLK triggers interrupt; DT read at that moment for direction.
// GPIO 18/19 support INPUT_PULLUP and external interrupts.
#define ENC1_CLK    18
#define ENC1_DT     19

// ── Encoder 2 — Middle finger ─────────────────────────────────────────────────
// GPIO 34/35 are input-only (no internal pull-up) but the KY-040 module has
// its own pull-up resistors, so INPUT mode is correct here.
#define ENC2_CLK    25
#define ENC2_DT     26

// ── Button — 37-in-1 kit button PCB ──────────────────────────────────────────
// Module is active-HIGH with built-in pull-down resistor on the PCB.
// Connect module's S pin here; use INPUT (no internal pull-up needed).
#define BTN_PIN      5

// ── WiFi access point (future) ────────────────────────────────────────────────
#define AP_SSID     "ESPHand"
#define AP_PASSWORD "esphand1"
