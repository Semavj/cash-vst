# Cash VST

Cash VST is a C++20 / JUCE 8 plugin suite that recreates Maj's Pro Tools vocal and mix template. One shared DSP library powers fourteen standalone processors and the Cash Rack host.

The visual system follows the locked Cash Rack `CR` mark: matte obsidian panels, brushed dark titanium hardware, thin rack rails, emerald LED metering, and the embedded logo in `assets/cash-rack-logo.jpg`.

## Products

| Target | Role |
| --- | --- |
| Cash Rack | All-in-one host with serial slots, parallel smash lane, delay/verb send lanes, macros, and flagship presets |
| Cash Tune | Scale-quantized vocal pitch correction |
| Cash Gate | Broadband / tonal vocal noise suppression |
| Cash EQ | 7-band channel EQ, Maag-style Air Band, telephone filter |
| Cash DeEss | Split or wideband sibilance control, default 4.8 kHz |
| Cash Comp | Opto, FET, VCA, and 3-band multiband compression |
| Cash Level | One-move vocal rider with gate and output |
| Cash Sat | Tube, tape, exciter, and Lo-Fi saturation with oversampling |
| Cash Flange | Stereo analog-style flanger |
| Cash Delay | Tempo-synced delay with slap, ping-pong, and feedback filters |
| Cash Verb | Hall and plate vocal reverb |
| Cash Double | Micro-pitch doubler, Mid/Side width, AutoPan |
| Cash Bus | Parallel FET/Opto smash compressor |
| Cash Limit | Lookahead true-peak limiter, default ceiling -0.1 dBTP |
| Cash Master | Submix tone, glue, sheen, width, and ceiling |

Formats: VST3 and Standalone on Linux and Windows, plus AU on macOS. AAX is enabled when `-DCASH_AAX_SDK_PATH` is set.

## Flagship presets

Cash Rack ships four chains calibrated to the measured dry/wet stems:

- **Cash Lead** — sub control, +150 Hz body, 550 Hz dip, air/presence lift, 4.8 kHz de-essing, stacked leveling, quiet plate.
- **Cash Adlibs** — telephone band-pass, stereo widening, long ~6.4 s verb.
- **Cash Throws** — tempo delay, flanger, doubler, plate.
- **Cash Master Bus** — submix glue, tone, and -0.1 dBTP limiting.

Each module has its own faceplate: EQ curve and Air knob, compressor VU and FET ratio bank, Auto-Tune-style pitch display, RVox-style faders, and the rest of the suite in the same rack language.

## Build

Requirements: CMake 3.22+, a C++20 compiler, and the JUCE 8 Linux packages if you are building on Linux (`libasound2-dev`, `libfreetype-dev`, `libx11-dev`, `libxrandr-dev`, `libxinerama-dev`, `libxcursor-dev`, `libxcomposite-dev`, `libgl1-mesa-dev`, `libfontconfig1-dev`).

JUCE 8 is fetched automatically at the pinned tag `8.0.18-security`.

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

Headless UI screenshots on Linux:

```bash
cmake --build build --target cash_ui_snapshots
xvfb-run -a ./build/tools/cash_ui_snapshots /opt/cursor/artifacts/ui-screenshots
```


On Linux, if the default `clang++` cannot link `libstdc++`, CMake selects `g++-13` automatically.

### macOS universal

```bash
cmake -B build -G Xcode \
  -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64" \
  -DCMAKE_OSX_DEPLOYMENT_TARGET=11.0
cmake --build build --config Release
packaging/macos/build-installer.sh build dist
```

`.github/workflows/build-macos.yml` builds the universal VST3, AU, and Standalone targets on `macos-14`, ad-hoc signs the bundles, and uploads `Cash-VST-Suite-macOS-Universal.pkg` plus the zip. Install notes are in `packaging/macos/README-MAC-INSTALL.txt`.

### Windows

```bash
cmake -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
```

### AAX

See [docs/AAX_AND_SIGNING.md](docs/AAX_AND_SIGNING.md).

```bash
cmake -B build -DCASH_AAX_SDK_PATH=/path/to/AAX_SDK
```

## Layout

```
libs/cash_dsp     shared real-time modules and Cash Rack engine
libs/cash_ui      LookAndFeel, meters, and bespoke module faceplates
plugins/CashRack  all-in-one host
plugins/standalone
plugins/common    DRY standalone wrapper
tests             DSP verification suite
assets            logo and measured reference curves
```

## Bundles

Each standalone target is an independent plugin with its own product name and plugin code, so modules can ship alone or in vocal, FX, and mastering bundles. Cash Rack hosts the same `CashModule` classes, so a fix in `libs/cash_dsp` lands in every product.

## Cloud builds

`.github/workflows/build.yml` builds macOS Universal VST3/AU and Windows x64 VST3, runs the DSP tests, and uploads artifacts. `.github/workflows/build-macos.yml` builds the universal installer on `macos-14`. AAX builds run only when the `AAX_SDK_URL` secret is set.
