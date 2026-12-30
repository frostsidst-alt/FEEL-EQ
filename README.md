# FEEL — six-band musical equalizer
Free, open-source beta project for an Audio Unit v2 on Mac, intended for Logic Pro and Ableton Live.
The design prioritizes six tactile controls over a complex surgical EQ.

## Controls
| Knob | Reference frequency | Filter | Gain range |
|---|---:|---|---:|
| Deep | 18 Hz | gentle low shelf | ±6 dB |
| Sub | 65 Hz | gentle low shelf | ±9 dB |
| Body | 280 Hz | broad bell (Q .70) | ±9 dB |
| Presence | 2.8 kHz | broad bell (Q .80) | ±9 dB |
| Air | 12 kHz | gentle high shelf | ±9 dB |
| Air Riser | 40 kHz | analog-inspired, sample-rate-aware high shelf | ±6 dB |

Air Riser approximates a 40 kHz analog shelf below Nyquist. At 48 kHz, +6 on
its knob corresponds to approximately +0.36 dB at 10 kHz and +1.42 dB at 20 kHz.
It is intentionally gentle and will not manufacture ultrasonic content.
Deep is a low shelf, so use restraint on bass-heavy mixes. The six controls
overlap naturally. The entire chain is minimum-phase IIR. It is not a spectral
processor, compressor, saturator, or automatic resonance suppressor.

A/B compares to dry. Output trim is manual; adjust to match perceived loudness.
Show or hide the response curve. The guidance is descriptive, not an AI listener;
the preset selector changes tone controls and trim, but never analyzes your audio.
Host automation and project-state saving are implemented through JUCE parameters.

## Cloud build
1. This project is in a public GitHub repository. Standard GitHub-hosted runners are free for public repositories.
2. Upload the **contents** of this folder, including its hidden `.github` folder.
3. Ensure Actions are enabled. The workflow "Build FEEL Audio Unit" runs on a
   standard macOS runner. Use "Run workflow" if no build is triggered.
4. On success, download the artifact FEEL-AU-macOS, unzip it, then unzip the
   inner FEEL-AU-macOS.zip. Follow INSTALL-MAC.txt.

The workflow checks filter stability and unity response, builds a universal
Apple Silicon/Intel AU, ad-hoc signs it and runs Apple auval. It only uploads
the installable artifact after successful validation. Check billing allowance
before running any private-repository workflow; public repositories expose source.
No development tooling is needed on the target Mac once the component is built.

## Local build (optional)
Requires Xcode/Command Line Tools, CMake 3.22+ and Git on macOS, with network access
to fetch the pinned JUCE 8.0.10 release. From the project root:
```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64" -DCMAKE_OSX_DEPLOYMENT_TARGET=11.0
cmake --build build --config Release --target FEEL_AU feel_dsp_test --parallel 3
ctest --test-dir build --output-on-failure
```
Find FEEL.component under build/FEEL_artefacts, then follow scripts/INSTALL-MAC.txt.

## Test status
The standalone C++ DSP tests have passed on Linux across 44.1/48/88.2/96/192 kHz.
The native AU wrapper, interface and macOS/DAW behavior require a successful cloud
build and actual DAW testing. This is source, not a compiled binary.
FEEL is released under the GNU Affero General Public License, version 3 (AGPL-3.0-only); see LICENSE. JUCE 8.0.10 is fetched from https://github.com/juce-framework/JUCE/tree/8.0.10 and used under its AGPLv3 option. The source and build scripts for the beta are available at https://github.com/frostsidst-alt/FEEL-EQ. Please retain the license and corresponding source when sharing a build.
