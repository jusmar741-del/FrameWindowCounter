# Frame Window Counter (Geode mod)

## Build locally
1. Install the Geode SDK + CLI: https://docs.geode-sdk.org/getting-started/
2. `geode sdk install` and set the `GEODE_SDK` env variable (the CLI does this).
3. In this folder:
   ```
   geode build
   ```
   The compiled `yourname.frame-window-counter.geode` appears in `build/`.
   Drop it in your Geometry Dash `geode/mods` folder.

## Build with no setup (GitHub)
Push this folder to a GitHub repo. The included workflow (`.github/workflows/build.yml`)
builds Windows, macOS and Android `.geode` files; download them from the Actions tab.

## Before you ship
- Change `id` and `developer` in `mod.json`.
- If your Geode SDK is newer than 4.0.0 you can raise `"geode"` in `mod.json`.

## Notes
- "Frame" = one physics step. At the default 240 TPS this matches the 240 Hz ("vanilla 240 FPS") frames in the example.
- If you use a TPS bypass, gaps are measured in steps, not real time.
