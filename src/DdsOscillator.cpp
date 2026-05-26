#include "DdsOscillator.h"
#include <math.h>

// Single sine table shared by all DdsOscillator instances.
// Built once on first begin() call — no RAM wasted until first use.
static float s_table[DDS_TABLE_SIZE];
static bool  s_tableReady = false;

static void ensureTable() {
    if (s_tableReady) return;
    for (int i = 0; i < DDS_TABLE_SIZE; i++) {
        s_table[i] = sinf(2.0f * (float)M_PI * (float)i / (float)DDS_TABLE_SIZE);
    }
    s_tableReady = true;
}

// ---------------------------------------------------------------------------

void DdsOscillator::begin(float freqHz, float sampleRate, float minVal, float maxVal) {
    ensureTable();
    _phase     = 0.0f;
    _increment = freqHz / sampleRate * (float)DDS_TABLE_SIZE;
    _minVal    = minVal;
    _maxVal    = maxVal;
}

void DdsOscillator::setFrequency(float freqHz, float sampleRate) {
    _increment = freqHz / sampleRate * (float)DDS_TABLE_SIZE;
}

void DdsOscillator::setRange(float minVal, float maxVal) {
    _minVal = minVal;
    _maxVal = maxVal;
}

void DdsOscillator::reset() {
    _phase = 0.0f;
}

float DdsOscillator::next() {
    int   idx  = (int)_phase & (DDS_TABLE_SIZE - 1);
    float norm = 0.5f + 0.5f * s_table[idx];
    _phase += _increment;
    if (_phase >= (float)DDS_TABLE_SIZE) _phase -= (float)DDS_TABLE_SIZE;
    return _minVal + norm * (_maxVal - _minVal);
}

float DdsOscillator::nextRaw(float amplitude) {
    int   idx = (int)_phase & (DDS_TABLE_SIZE - 1);
    float val = amplitude * s_table[idx];
    _phase += _increment;
    if (_phase >= (float)DDS_TABLE_SIZE) _phase -= (float)DDS_TABLE_SIZE;
    return val;
}

float DdsOscillator::peek(float amplitude) const {
    int idx = (int)_phase & (DDS_TABLE_SIZE - 1);
    return amplitude * s_table[idx];
}

float DdsOscillator::advance() {
    float p = _phase / (float)DDS_TABLE_SIZE;   // normalise to [0.0, 1.0)
    _phase += _increment;
    if (_phase >= (float)DDS_TABLE_SIZE) _phase -= (float)DDS_TABLE_SIZE;
    return p;
}
