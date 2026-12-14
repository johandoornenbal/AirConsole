# AirConsole

Airwindows PurestConsole4 in a cream, charcoal and brass studio interface for REAPER and other VST3 hosts. AirConsole is a stereo effect for Apple Silicon Macs.

![AirConsole in Bus mode with stereo analog meters, input and output spectra, and the Airwindows Meter](docs/bus-mode.png)

## Modes

| CHA / BUS | Default DSP value | Use |
| --- | ---: | --- |
| **Channel** | 0 | PurestConsole4 channel encoding. Put an instance on each source track feeding the console bus. |
| **No processing** | 0.5 | Exact stereo passthrough. Smooth, Pan and Fader are inactive in this position. |
| **Bus** | 1 | PurestConsole4 bus decoding. Put an instance on the receiving bus. |

The **Blend** controls under Channel and Bus send the original continuous CHA / BUS value to PurestConsole4. Channel spans **0.00–0.49** and Bus spans **0.51–1.00**. Moving either toward **0.50** blends out its console curve at the original point in the signal chain. Only the active mode's Blend control is editable and both values are saved independently. The middle position stays an exact passthrough. Older projects reopen at the original full-strength endpoints.

**Smooth**, **Pan** and **Fader** use the original PurestConsole4 controls and defaults. Fader spans the right edge in every mode. Double-click a control to reset it, or type a value in its field. The project saves the mode, control values and editor size.

The left and right **analog-style output meters** show sample peaks in dBFS, with damped needles, in all three modes. **Bus** also opens a stereo power spectrum with gold input and teal output traces and the **Airwindows Meter** on the bus output. Click the Airwindows Meter to pause or resume its history, or double-click to clear it.

### Chris Johnson on Blend

> To pull back the level, you can turn the fader down, and that’s normal. Or, if you sneakily lower the Channel control to be closer to 0.5, what you’re doing is a subtle dry/wet between what Channel is supposed to do, and bypassing it. And when Channel is distorting… you’re manipulating Console itself to have a subtly different transfer function that leans in the direction of the buss processing, meaning it’s anti-distorting… and that drops things back in the stereo picture. So you have the fader option for make thing quieter… and the extra option of quieter and a bit farther back in the image.
>
> The same works on the buss, but it reduces the amount of glue and Console effect when you use that to bring stuff forward. But for a very subtle effect on the whole texture of the track? It’s there for you if that’s what works in your situation.

— Chris Johnson, Airwindows

## Install on a Mac

Close your DAW. Install the Xcode Command Line Tools with `xcode-select --install` and install CMake 3.22 or later, for example with `brew install cmake`. From a native Apple Silicon terminal:

```bash
git clone https://github.com/johandoornenbal/AirConsole.git
cd AirConsole
bash scripts/build-sign-install-mac.sh
```

The installer builds, tests, ad-hoc signs and verifies the VST3 before installing it to `~/Library/Audio/Plug-Ins/VST3`. Reopen the DAW or rescan VST3s afterwards. The minimum deployment target is macOS 11.

To install a signed bundle from GitHub Actions, extract the archive and run from the checkout:

```bash
bash scripts/build-sign-install-mac.sh --install-only "/path/to/AirConsole.vst3"
```

Use `--help` for the build and install directory overrides.

## Build and test

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel 3
ctest --test-dir build --output-on-failure
```

Use `-DJUCE_PATH=/path/to/JUCE` for an existing JUCE 8.0.12 checkout, or `-DAIRCONSOLE_DSP_ONLY=ON` to run the upstream DSP comparison without JUCE. The tests compare the Channel and Bus engines directly against upstream in float and double precision. They also cover exact passthrough, monitor routing, the editor's three positions and project state.

PurestConsole4 and Airwindows Meter by Chris Johnson. See [third-party attribution](THIRD_PARTY.md).
