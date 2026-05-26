#ifndef DDS_OSCILLATOR_H
#define DDS_OSCILLATOR_H

#include <Arduino.h>

// Sine table size — must be a power of 2.
// Larger = smoother output at high freq / low sample-rate ratios.
// 256  →  1 KB RAM    (good for AVR / Uno)
// 1024 →  4 KB RAM    (Teensy, ESP32, ARM)
// If you change this value you must recompile the library, not just your sketch.
#ifndef DDS_TABLE_SIZE
#define DDS_TABLE_SIZE 256
#endif

#if (DDS_TABLE_SIZE & (DDS_TABLE_SIZE - 1)) != 0
#error "DDS_TABLE_SIZE must be a power of 2 (e.g. 64, 128, 256, 512, 1024)"
#endif

// Phase-accumulator DDS oscillator backed by a shared sine lookup table.
// All instances share one copy of the table — safe to create many oscillators.
//
// Typical usage:
//   DdsOscillator osc;
//   osc.begin(1.0f, 100.0f, -1.0f, 1.0f);  // 1 Hz, 100 Hz sample rate
//   float v = osc.next();                   // call once per sample tick
class DdsOscillator {
public:
    // Configure oscillator. Call once (or whenever parameters change).
    //   freqHz     — output frequency in Hz
    //   sampleRate — how many times per second next() will be called
    //   minVal     — lower bound of scaled output (next())
    //   maxVal     — upper bound of scaled output (next())
    void begin(float freqHz, float sampleRate, float minVal, float maxVal);

    // Update frequency without resetting phase (e.g. for glide / sweep).
    void setFrequency(float freqHz, float sampleRate);

    // Update output range without resetting phase.
    void setRange(float minVal, float maxVal);

    // Reset phase accumulator to 0 (phase-coherent restart).
    void reset();

    // Advance phase and return value scaled to [minVal, maxVal].
    float next();

    // Advance phase and return raw sine in [-amplitude, +amplitude].
    float nextRaw(float amplitude = 1.0f);

    // Read current value without advancing phase.
    float peek(float amplitude = 1.0f) const;

    // Advance phase by one tick and return the normalised phase in [0.0, 1.0).
    // One full waveform cycle spans the entire 0 → 1 range.
    // Use this to build custom waveforms (sawtooth, triangle, square, etc.)
    // without going through the sine table — see README for examples.
    float advance();

private:
    float _phase     = 0.0f;
    float _increment = 0.0f;
    float _minVal    = -1.0f;
    float _maxVal    =  1.0f;
};

#endif // DDS_OSCILLATOR_H
