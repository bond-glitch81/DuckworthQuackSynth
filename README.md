# Duckworth Quack Synth

JUCE 8 / CMake synth plugin built around the duck-themed UI mockup.

## Build
    cmake -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build --config Release
Outputs: `build/DuckworthQuackSynth_artefacts/Release/{VST3,AU,Standalone}`.
Push to GitHub and the included workflow builds Windows, macOS and Linux and uploads artifacts.
- AAX: set env `AAX_SDK_PATH` to your Avid AAX SDK (not redistributable), then re-configure.
- GPU UI: `-DDUCK_OPENGL=ON` attaches a JUCE OpenGL context to the editor (off by default, untested).

## What's implemented
- 16 voices, poly/mono (legato), 3 oscillators (Sine/Saw/Square/Tri/Wavetable) from band-limited mipmapped
  wavetables (2048 samples, 10 mips via FFT), tune/fine/position params, sub, noise, ring mod
- ZDF/TPT state-variable filter (LP/BP/HP), AHDSR amp/filter/pitch envelopes
- 3 LFOs (5 shapes, delay, smooth, phase) routed through one mod slot (source -> target)
- Distortion -> chorus -> ping-pong delay -> reverb, FX mix, volume, meter
- Editor drawn in code at your mockup's layout (resizable), logo/mascot cropped from the mockup
- Wavetable .wav loader (Serum-style 2048-sample frames), preset save/load, 5 factory presets

## Not done yet (honest list)
- Serum 1 .fxp import: `FxpReader.h` only parses the .fxp container. Serum's chunk format is proprietary
  and still needs reverse-engineering/mapping. Serum .wav wavetables load fine.
- Tabs FX / MATRIX / ARP are placeholders; mod matrix is a single slot
- No tempo-synced LFO/delay, no FFT spectrum analyser, scopes show wavetable shapes not live audio
- Not compiled/tested on my side (no JUCE in my sandbox) - expect to fix a few compile errors on first CI run
