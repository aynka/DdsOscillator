// BasicOscillator — DdsOscillator library example
//
// Generates a 1 Hz sine wave at 100 Hz sample rate and prints
// (milliseconds, value) CSV to Serial. Open Serial Plotter to visualise.

#include <DdsOscillator.h>

DdsOscillator osc;

static const float FREQ_HZ      = 1.0f;
static const float SAMPLE_RATE  = 100.0f;                  // samples/sec
static const uint32_t TICK_US   = 1000000UL / (uint32_t)SAMPLE_RATE;

static uint32_t nextTickUs;

void setup() {
    Serial.begin(115200);
    osc.begin(FREQ_HZ, SAMPLE_RATE, -1.0f, 1.0f);
    nextTickUs = micros();
}

void loop() {
    uint32_t now = micros();
    if ((int32_t)(now - nextTickUs) >= 0) {
        nextTickUs += TICK_US;

        float val = osc.next();
        Serial.print(millis());
        Serial.print(',');
        Serial.println(val, 4);
    }
}
