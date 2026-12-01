# StutterBox – vocal stutter plugin (VST3 / AU)

Capture a vocal, click the waveform to choose the start point, select repeats (2/4/8) and rate (1/32, 1/16, 1/8, 1/4), then optionally enable Fade In, Pan, Phone, Chorus or Backverb. Build + Preview creates a tempo-aligned 24-bit WAV that can be dragged into a DAW. Tempo is read from the host when available and otherwise defaults to 120 BPM.

## Build installers with GitHub Actions

1. Create a GitHub repository and upload the **contents** of this folder, including the hidden `.github` folder and `installer-windows.iss`.
2. Open the repository's **Actions** tab.
3. Select **Build StutterBox Installers** and click **Run workflow**, or push a commit to start it automatically.
4. When both jobs finish, open the workflow run and download the two artifacts:
   - `StutterBox-Windows-Installer` contains `StutterBox-Windows-Setup.exe`.
   - `StutterBox-Mac-Installer` contains `StutterBox-Mac.pkg`.
5. On Windows, run the installer and then restart/rescan plugins in your DAW. It installs the VST3 under `C:\Program Files\Common Files\VST3`.
6. On macOS, open the package and follow the installer. It installs VST3 and AU in the standard system plugin folders.

The installers are not code-signed or notarized. Windows SmartScreen or macOS Gatekeeper may show a warning. Only proceed if you trust the build you created from this source repository. For distribution to other users, use appropriate code signing/notarization.

## Local build (developers)

Requires CMake 3.22+, Visual Studio 2022 on Windows or Xcode on macOS. JUCE 7.0.12 is fetched by CMake.

```sh
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
```

Build outputs are under `build/StutterBox_artefacts/Release/`.

## Important notes

- The source has not been compiled or runtime-tested in this environment. The first GitHub Actions run is the real build test; if it fails, share the red error log.
- JUCE licensing: check the applicable JUCE GPLv3/commercial licensing terms before distributing a closed-source plugin.
- Update the company name and plugin manufacturer/code identifiers in `CMakeLists.txt` before public release.
