# Allocator

A multiband distortion pedal plugin for macOS (AU + VST3 + Standalone). The
input signal is split by frequency into several bands, each with its own
circuit-modelled distortion (Fuzz Face, Tube Screamer, Big Muff, and more),
its own FX loop (built-in stock effects or a hosted third-party plugin), and
independent dry/wet blending — everything recombines through global macro
controls. A built-in practice keyboard (Electric/Organ/Acoustic tones, with
its own Bass/Mid/Treble) lets you play through the whole effects chain
without a DAW.

## Download

Grab the latest build from the [Releases](../../releases) page. The zip
contains:

- `Allocator.component` — Audio Unit (AU)
- `Allocator.vst3` — VST3
- `Allocator.app` — standalone application

## Installing

1. Unzip the download.
2. Move `Allocator.component` to `~/Library/Audio/Plug-Ins/Components/`.
3. Move `Allocator.vst3` to `~/Library/Audio/Plug-Ins/VST3/`.
4. Move `Allocator.app` anywhere you like (e.g. `/Applications`) if you want
   to run it standalone without a DAW.
5. Rescan plugins in your DAW (Logic, Ableton Live, etc.) if it doesn't pick
   it up automatically.

### Gatekeeper warning ("Allocator can't be opened because it is from an
unidentified developer")

This build isn't code-signed or notarized by Apple, so macOS will warn about
it the first time. To open it anyway:

- **Right-click** (or Control-click) the app/plugin → **Open** → confirm in
  the dialog that appears, **or**
- Go to **System Settings → Privacy & Security**, scroll down, and click
  **"Open Anyway"** next to the Allocator warning, **or**
- Run this in Terminal to clear the quarantine flag directly:
  ```
  xattr -cr /path/to/Allocator.component /path/to/Allocator.vst3 /path/to/Allocator.app
  ```

## Building from source

Requires [JUCE](https://github.com/juce-framework/JUCE) checked out at
`~/JUCE` (or `%USERPROFILE%\JUCE` on Windows), plus CMake and a C++
toolchain.

```
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

Formats built: AU + VST3 + Standalone on macOS; VST3 + Standalone elsewhere.

## License

This project's own source code is released under
[CC0 1.0](LICENSE) (public domain dedication).

It's built on [JUCE](https://juce.com/), which has its own licensing terms
(a commercial license, or AGPLv3 compliance for free/open-source use) —
worth checking JUCE's current license terms directly if you're redistributing
a build. The vendored [chowdsp_wdf](https://github.com/Chowdhury-DSP/chowdsp_wdf)
library (used for the circuit-modelled distortion) is BSD-3-Clause.
