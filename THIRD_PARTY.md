# Attribution and provenance

- **PurestConsole4** by Chris Johnson / Airwindows (MIT), pinned to
  [6d87013e5091dbc907af7d62ab9451c0afb44b6e](https://github.com/airwindows/airwindows/tree/6d87013e5091dbc907af7d62ab9451c0afb44b6e/plugins/LinuxVST/src/PurestConsole4).
  Original source and license are in `third_party/airwindows`. The two processing
  bodies are ported to a standalone engine with the same arithmetic and state
  initialization, with fixed dither seeds for reproducible comparisons.
- **Airwindows Meter** by Chris Johnson, with initial meter code by Paul Walker
  (MIT), pinned to
  [11a8ac8fc576018bb2186212f4a858e235e5fa92](https://github.com/airwindows/Meter/tree/11a8ac8fc576018bb2186212f4a858e235e5fa92).
  The extracted analysis and view are the same adaptations used in
  [LUFScompensation](https://github.com/johandoornenbal/LUFScompensation/tree/21a5b66d0e1c0bcbc2646d713cba7f5197930e32)
  and retain their bundled license. The Bus input/output spectrum and meter feed
  are also adapted from that project.
- The visual style and analog output meters are adapted from
  [AirEq Studio](https://github.com/johandoornenbal/AirEq) (MIT).
- **JUCE** 8.0.12 is pinned to
  [29396c22c93392d6738e021b83196283d6e4d850](https://github.com/juce-framework/JUCE/tree/29396c22c93392d6738e021b83196283d6e4d850).
  JUCE is licensed separately under AGPLv3 or commercial terms. The wrapper's
  MIT license does not override JUCE's terms or the bundled VST3 SDK notices.
