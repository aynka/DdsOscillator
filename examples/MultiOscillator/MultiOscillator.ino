// MultiOscillator — DdsOscillator library example
//
// Runs several oscillators simultaneously — typical usage for test-data
// generation (e.g. simulating a 3-axis accelerometer + system health signals).
//
// All oscillators share one sine table, so RAM cost is table + 4 floats/instance.
//
// Output: CSV columns  time_ms, accel_x, accel_y, accel_z, cpu_load
// Open Serial Plotter to see all four waveforms overlaid.

#include <DdsOscillator.h>

static const float SAMPLE_RATE = 1000.0f;   // Hz — call loop at this rate
static const uint32_t TICK_US  = 1000000UL / (uint32_t)SAMPLE_RATE;

// 3-axis accelerometer: each axis at a different frequency, ±10 m/s²
DdsOscillator accelX;   // 1.0 Hz
DdsOscillator accelY;   // 2.3 Hz
DdsOscillator accelZ;   // 5.7 Hz

// Slow CPU-load wave: 0.2 Hz, 5–85 %
DdsOscillator cpuLoad;

static uint32_t nextTickUs;

void setup() {
    Serial.begin(115200);

    accelX.begin(1.0f,  SAMPLE_RATE, -10.0f, 10.0f);
    accelY.begin(2.3f,  SAMPLE_RATE, -10.0f, 10.0f);
    accelZ.begin(5.7f,  SAMPLE_RATE, -10.0f, 10.0f);
    cpuLoad.begin(0.2f, SAMPLE_RATE,   5.0f, 85.0f);

    // Print header for Serial Plotter / CSV import
    Serial.println("time_ms,accel_x,accel_y,accel_z,cpu_pct");

    nextTickUs = micros();
}

void loop() {
    uint32_t now = micros();
    if ((int32_t)(now - nextTickUs) >= 0) {
        nextTickUs += TICK_US;

        Serial.print(millis());
        Serial.print(',');
        Serial.print(accelX.next(), 3);
        Serial.print(',');
        Serial.print(accelY.next(), 3);
        Serial.print(',');
        Serial.print(accelZ.next(), 3);
        Serial.print(',');
        Serial.println(cpuLoad.next(), 1);
    }
}
