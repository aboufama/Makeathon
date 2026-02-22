#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_FXOS8700.h>
#include <Adafruit_FXAS21002C.h>
#include <Adafruit_AHRS_Madgwick.h>

// ── Pin definitions ───────────────────────────────────────────────────────────
#define ENC1_CLK  18
#define ENC1_DT   19
#define ENC2_CLK  25
#define ENC2_DT   26
#define BTN_PIN    5
#define SDA_PIN   21
#define SCL_PIN   22

// ── Sensors ───────────────────────────────────────────────────────────────────
Adafruit_FXOS8700   accel_mag(0x8700A, 0x8700B);
Adafruit_FXAS21002C gyro(0x0021002C);
Adafruit_Madgwick   madgwick;

// ── Encoder state ─────────────────────────────────────────────────────────────
volatile int enc1 = 0;
volatile int enc2 = 0;

void IRAM_ATTR isr1() { enc1 += digitalRead(ENC1_DT) ? 1 : -1; }
void IRAM_ATTR isr2() { enc2 += digitalRead(ENC2_DT) ? 1 : -1; }

// ── Timing ────────────────────────────────────────────────────────────────────
#define IMU_HZ      100
#define IMU_PERIOD  (1000 / IMU_HZ)   // ms

unsigned long lastImu = 0;
int lastEnc1 = 0, lastEnc2 = 0, lastBtn = -1;

void setup() {
    Serial.begin(115200);
    delay(200);

    // I2C
    Wire.begin(SDA_PIN, SCL_PIN);
    delay(100);

    // Encoders
    pinMode(ENC1_CLK, INPUT_PULLUP);
    pinMode(ENC1_DT,  INPUT_PULLUP);
    attachInterrupt(digitalPinToInterrupt(ENC1_CLK), isr1, FALLING);

    pinMode(ENC2_CLK, INPUT_PULLUP);
    pinMode(ENC2_DT,  INPUT_PULLUP);
    attachInterrupt(digitalPinToInterrupt(ENC2_CLK), isr2, FALLING);

    // Button
    pinMode(BTN_PIN, INPUT);

    // IMU — init accel/mag then gyro
    if (!accel_mag.begin()) {
        Serial.println("S,imu_fail");
        Serial.println("ERR: FXOS8700 not found — check SDA/SCL/power");
        while (true) delay(1000);
    }
    if (!gyro.begin()) {
        Serial.println("S,imu_fail");
        Serial.println("ERR: FXAS21002C not found — check SDA/SCL/power");
        while (true) delay(1000);
    }

    madgwick.begin(IMU_HZ);
    Serial.println("S,ready");
}

void loop() {
    // ── Encoders ──────────────────────────────────────────────────────────────
    noInterrupts();
    int e1 = enc1;
    int e2 = enc2;
    interrupts();

    if (e1 != lastEnc1) { Serial.printf("E1,%d\n", e1 * 18); lastEnc1 = e1; }
    if (e2 != lastEnc2) { Serial.printf("E2,%d\n", e2 * 18); lastEnc2 = e2; }

    // ── Button ────────────────────────────────────────────────────────────────
    int btn = digitalRead(BTN_PIN);
    if (btn != lastBtn) { Serial.printf("B,%d\n", btn); lastBtn = btn; }

    // ── IMU at 100 Hz ─────────────────────────────────────────────────────────
    unsigned long now = millis();
    if (now - lastImu < IMU_PERIOD) return;
    lastImu = now;

    sensors_event_t a, m, g;
    accel_mag.getEvent(&a, &m);
    gyro.getEvent(&g);

    // Update Madgwick filter (gyro rad/s, accel m/s², mag uT)
    madgwick.update(
        g.gyro.x,          g.gyro.y,          g.gyro.z,
        a.acceleration.x,  a.acceleration.y,  a.acceleration.z,
        m.magnetic.x,      m.magnetic.y,      m.magnetic.z
    );

    float qw, qx, qy, qz;
    madgwick.getQuaternion(&qw, &qx, &qy, &qz);
    Serial.printf("Q,%.4f,%.4f,%.4f,%.4f\n", qw, qx, qy, qz);
}
