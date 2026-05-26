# DdsOscillator

An Arduino library for efficient sine wave generation using **Direct Digital Synthesis (DDS)** — a phase-accumulator technique that produces smooth, frequency-accurate waveforms with no runtime trigonometry.

All oscillator instances share a single sine lookup table, so you can run many simultaneous waveforms with minimal overhead. Well suited for test-data generation, sensor simulation, motor/signal emulation, and any application that needs deterministic periodic signals on a microcontroller.

---

## How it works

On the first `begin()` call the library builds a sine lookup table once and stores it in RAM. Each `DdsOscillator` instance keeps only a **phase accumulator** and **phase increment** (4 floats / 16 bytes). Every call to `next()` does one table lookup and one addition — no `sin()` / `cos()` at runtime.

```
phase += increment          // advance by freqHz / sampleRate * TABLE_SIZE
index  = (int)phase & mask  // wrap with bitmask (power-of-2 table)
value  = table[index]       // O(1) lookup
```

---

## Installation

**Arduino Library Manager (recommended)**
1. Open the Arduino IDE and go to **Sketch → Include Library → Manage Libraries…**
2. Search for **DdsOscillator** and click **Install**.

**Manual install**
1. Download this repository as a ZIP.
2. In the Arduino IDE choose **Sketch → Include Library → Add .ZIP Library…** and select the file.
3. Restart the IDE.

---

## Quick start

```cpp
#include <DdsOscillator.h>

DdsOscillator osc;

void setup() {
    Serial.begin(115200);
    // 1 Hz sine, sampled at 100 Hz, output range -1.0 … +1.0
    osc.begin(1.0f, 100.0f, -1.0f, 1.0f);
}

void loop() {
    // Call exactly once per sample tick (every 10 ms at 100 Hz)
    float v = osc.next();
    Serial.println(v, 4);
    delay(10);
}
```

Open **Tools → Serial Plotter** to see the waveform live.

---

## API reference

### Initialization

```cpp
void begin(float freqHz, float sampleRate, float minVal, float maxVal);
```
Configures the oscillator and resets the phase to zero. Builds the shared sine table on the very first call (subsequent calls are instant).

| Parameter    | Description |
|--------------|-------------|
| `freqHz`     | Waveform frequency in Hz |
| `sampleRate` | Number of times per second `next()` will be called |
| `minVal`     | Lower bound of the scaled output from `next()` |
| `maxVal`     | Upper bound of the scaled output from `next()` |

---

### Generating samples

```cpp
float next();
```
Advances the phase and returns a value **scaled to `[minVal, maxVal]`**. Call this once per sample tick.

```cpp
float nextRaw(float amplitude = 1.0f);
```
Advances the phase and returns a **raw sine** in `[-amplitude, +amplitude]`. Useful when you need a bipolar signal centered on zero.

```cpp
float peek(float amplitude = 1.0f) const;
```
Returns the current value **without advancing** the phase. Safe to call from multiple places in the same tick.

---

### Runtime updates

```cpp
void setFrequency(float freqHz, float sampleRate);
```
Changes the frequency **without resetting phase** — suitable for smooth frequency glides or sweeps.

```cpp
void setRange(float minVal, float maxVal);
```
Changes the output range of `next()` without resetting phase.

```cpp
void reset();
```
Resets the phase accumulator to zero for a phase-coherent restart.

```cpp
float advance();
```
Advances the phase by one tick and returns the **current normalised phase in `[0.0, 1.0)`** — one full waveform cycle spans the entire 0 → 1 range. Use this to build custom waveforms without going through the sine table. See [Extending for other waveforms](#extending-for-other-waveforms) below.

---

## Extending for other waveforms

The sine table is only one possible shape. `advance()` exposes the raw phase accumulator, letting you build **any** periodic waveform at the same frequency and sample rate.

### Square wave

The simplest transform: threshold the sine on its sign. No need for `advance()`.

```cpp
float squareNext(DdsOscillator& osc, float amplitude) {
    return (osc.nextRaw(1.0f) >= 0.0f) ? amplitude : -amplitude;
}
```

### Sawtooth wave

A linear ramp from `−amplitude` to `+amplitude` over one cycle.

```cpp
float sawtoothNext(DdsOscillator& osc, float amplitude) {
    float p = osc.advance();               // 0.0 … <1.0
    return (p * 2.0f - 1.0f) * amplitude;
}
```

### Triangle wave

Rises from `−amplitude` to `+amplitude` over the first half-cycle, then falls back.

```cpp
float triangleNext(DdsOscillator& osc, float amplitude) {
    float p = osc.advance();
    return (1.0f - fabsf(p * 2.0f - 1.0f)) * 2.0f * amplitude - amplitude;
}
```

### Custom lookup table

Point `advance()` at any table you supply — a measured sensor curve, a MIDI wavetable, a soft-clipped shape, etc.

```cpp
// Values in [-1.0, +1.0]; length must equal DDS_TABLE_SIZE
static const float myWave[DDS_TABLE_SIZE] = { /* ... */ };

float customNext(DdsOscillator& osc, float amplitude) {
    float p = osc.advance();
    int   i = (int)(p * DDS_TABLE_SIZE) & (DDS_TABLE_SIZE - 1);
    return myWave[i] * amplitude;
}
```

### All four shapes from one oscillator (phase-locked)

`peek()` reads the sine without advancing; `advance()` then steps the phase once — so all four values land on the **same tick**:

```cpp
DdsOscillator osc;
const float AMP = 1.0f;

void setup() {
    osc.begin(2.0f, 1000.0f, -AMP, AMP);
}

void loop() {
    float sine = osc.peek(AMP);                                          // sine at current phase …
    float p    = osc.advance();                                          // … then step forward once

    float sq   = (p < 0.5f) ? AMP : -AMP;                              // square
    float saw  = (p * 2.0f - 1.0f) * AMP;                              // sawtooth
    float tri  = (1.0f - fabsf(p * 2.0f - 1.0f)) * 2.0f * AMP - AMP; // triangle

    // sine, sq, saw, tri are all phase-coherent
}
```

> `fabsf` is declared in `<math.h>`, which the library already includes.

---

## Examples

### BasicOscillator
Generates a 1 Hz sine wave at 100 Hz sample rate and streams `time_ms, value` CSV to Serial. Open Serial Plotter to visualise.

### MultiOscillator
Runs four oscillators simultaneously — three accelerometer axes at 1.0 / 2.3 / 5.7 Hz and a slow CPU-load wave at 0.2 Hz — at 1000 Hz sample rate. Demonstrates the shared-table advantage: many oscillators, one table.

```
time_ms, accel_x, accel_y, accel_z, cpu_pct
```

---

## Configuration

### Table size

The default sine table has **256 entries** (1 KB RAM). For higher output quality at large frequency-to-sample-rate ratios, increase it by defining `DDS_TABLE_SIZE` **before** including the library header:

```cpp
#define DDS_TABLE_SIZE 1024   // 4 KB — good for Teensy / ESP32 / ARM
#include <DdsOscillator.h>
```

> **Note:** `DDS_TABLE_SIZE` must be a **power of 2** (64, 128, 256, 512, 1024 …).  
> The library will emit a `#error` at compile time if it is not.  
> Changing this value requires recompiling the library, not just the sketch.

### RAM usage

| Table size | RAM for table | Bytes per extra oscillator |
|:----------:|:-------------:|:--------------------------:|
| 64         | 256 B         | 16 B                       |
| 128        | 512 B         | 16 B                       |
| **256** *(default)* | **1 KB** | **16 B**          |
| 512        | 2 KB          | 16 B                       |
| 1024       | 4 KB          | 16 B                       |

---

## Compatibility

| Platform | Notes |
|----------|-------|
| AVR (Uno, Mega, Nano…) | Default 256-entry table fits in 1 KB RAM |
| ARM (Teensy 4.x, Due…) | Can use 1024-entry table comfortably |
| ESP8266 / ESP32 | Fully supported |
| RP2040 (Pico) | Fully supported |
| `architectures=*` | No architecture-specific code |

Requires only `<math.h>` (`sinf`), which is available on all Arduino-compatible platforms.

---

## License

see [UNLICENSE](UNLICENSE) for full text.
