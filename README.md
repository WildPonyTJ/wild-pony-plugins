# Wild Pony plugins

- **Wild Pony - Mod**: BBD-style pitch vibrato (Wobble) into a stereo chorus / flanger (Shimmer Ride). `Mod/`
- **Wild Pony - Verb**: cinematic hall with a Modern / 80s / 70s character switch, Lexicon-style Wander, Blackhole-style Gravity swell, octave-up shimmer and freeze. Same faceplate, big Mix knob. `Verb/`

Shared look (faceplate, knobs, fonts, logo) lives in `Shared/` so every Wild Pony plugin matches.

## Get the Mac build
Every push to `main` builds the Mac AU + VST3 on GitHub. Open the **Actions** tab, click the latest
"Build Mac plugins" run, and download **Wild-Pony-Mod-mac** or **Wild-Pony-Verb-mac** at the bottom. Install steps are in `INSTALL.txt`.

## Build locally
```
git clone --depth 1 --branch 8.0.4 https://github.com/juce-framework/JUCE.git JUCE
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```
Pro Tools (AAX): add `-DAAX_SDK_PATH=/path/to/aax-sdk` once you have Avid's SDK and PACE signing.

Fonts: Jost, SIL Open Font License (`Shared/Resources/Jost-OFL.txt`).
