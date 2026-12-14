# AirConsole

Airwindows PurestConsole4 in a cream, charcoal and brass studio interface for REAPER and other VST3 hosts. AirConsole is a stereo effect for Apple Silicon Macs.

![AirConsole in Bus mode with stereo analog meters, input and output spectra, and the Airwindows Meter](docs/bus-mode.png)

## Modes

| CHA / BUS | Host value | Use |
| --- | ---: | --- |
| **Channel** | 0 | PurestConsole4 channel encoding. Put an instance on each source track feeding the console bus. |
| **No processing** | 0.5 | Exact stereo passthrough. Smooth, Pan and Fader are inactive in this position. |
| **Bus** | 1 | PurestConsole4 bus decoding. Put an instance on the receiving bus. |

**Smooth**, **Pan** and **Fader** use the original PurestConsole4 controls and defaults. Fader spans the right edge in every mode. Double-click a control to reset it, or type a value in its field. The project saves the mode, control values and editor size.

The left and right **analog-style output meters** show sample peaks in dBFS, with damped needles, in all three modes. **Bus** also opens a stereo power spectrum with gold input and teal output traces and the **Airwindows Meter** on the bus output. Click the Airwindows Meter to pause or resume its history, or double-click to clear it.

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
