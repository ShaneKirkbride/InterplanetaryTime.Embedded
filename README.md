# Interplanetary Time Embedded Clock (ESP32 + ST7789)

An Arduino/ESP32 project that turns a small TFT display into an **Interplanetary Time Clock**.  
It connects to Wi‑Fi, detects your location, fetches planetary local solar time data from a remote API, and renders a live clock with planet-specific color themes.

---

## What this project does

- Connects an ESP32 device to Wi‑Fi.
- Resolves approximate location from IP geolocation.
- Calls the Interplanetary Time API to fetch per-planet time snapshots.
- Displays the selected planet’s current time (`HH:MM:SS`) on a 240x135 ST7789 screen.
- Animates the time with a flame-style gradient that can be toggled on/off.
- Shows health indicators for Wi‑Fi, API, and location.
- Reads battery percentage/voltage from a MAX17048 fuel gauge.
- Saves user preferences (selected planet + last location) in NVS (`Preferences`).

---

## Hardware and software assumptions

This code targets an ESP32 board with:

- ST7789 display (Adafruit GFX/ST7789 stack)
- MAX17048 fuel gauge on I2C
- Two (optionally three) buttons

The sketch references board-specific pins/macros like `TFT_CS`, `TFT_DC`, `TFT_RST`, `TFT_BACKLITE`, and `TFT_I2C_POWER`, so this is best suited for boards that expose those symbols (for example, Adafruit boards with integrated TFT support).

---

## Repository layout

- `ITL_CLock/ITL_CLock.ino` — startup + main loop orchestration.
- `ITL_CLock/Config.h` — app constants (poll rates, button pins, TLS settings, CA bundle).
- `ITL_CLock/Models.h` — core shared models (`Site`, `Planet`, `AppState`).
- `ITL_CLock/Display.*` — display lifecycle and top-level render call.
- `ITL_CLock/Widgets.*` — UI widgets (header, animated time, footer status).
- `ITL_CLock/GradientTimeRenderer.*` — animated gradient/flame rendering primitives.
- `ITL_CLock/ColorMaps.*` — color palettes used by planet themes.
- `ITL_CLock/LocationService.*` — IP geolocation lookup.
- `ITL_CLock/ItlClient.*` — HTTPS request + JSON parsing for snapshot data.
- `ITL_CLock/NetUtils.*` — Wi‑Fi connection logic, DNS helpers, NTP sync.
- `ITL_CLock/PowerMonitor.*` — MAX17048 abstraction (`IPowerMonitor` interface + implementation).
- `ITL_CLock/PreferencesStore.*` — persisted local settings via NVS.
- `ITL_CLock/Buttons.h` — debounced button edge detection.
- `ITL_CLock/secrets.Example.h` — template for Wi‑Fi credentials.

---

## Runtime architecture (how it works)

### 1) Boot (`setup`)

1. Initialize serial and Wi‑Fi station mode.
2. Initialize display and widget system.
3. Initialize battery monitor.
4. Initialize buttons.
5. Load saved preferences (planet + last known location).
6. Connect to Wi‑Fi.
7. Sync system time via NTP (required for strict TLS certificate validation and snapshot aging).
8. Resolve location via `ip-api.com` if possible; fallback to saved location.
9. Fetch first interplanetary snapshot from API.
10. Draw first screen.

### 2) Main loop (`loop`)

- Handle button presses for planet selection and flame toggle.
- Keep Wi‑Fi connected.
- Poll battery status.
- Refresh remote snapshot every `ITL_POLL_MS` (default 60s).
- Repaint UI:
  - ~30 FPS when flame animation is enabled.
  - 1 Hz when flame animation is disabled.

### 3) Rendering strategy

The UI is split into widgets:

- **Header**: selected planet + battery icon.
- **Main time area**: large animated `HH:MM:SS` rendering.
- **Footer**: small status glyphs for Wi‑Fi / ITL / location.

Widgets maintain small internal caches and only redraw when data changes (dirty rendering), reducing unnecessary pixel writes and improving responsiveness.

---

## API integration details

`ItlClient` performs a manual HTTPS GET using `WiFiClientSecure`:

- Host: `api.blazestonetechnologies.com`
- Path: `/api/clock/snapshot?lat=...&lon=...&tz=...&shiftWithObserverLongitude=true`

It supports reading both `Content-Length` and chunked HTTP responses. JSON is parsed with ArduinoJson and mapped into the local `Planet` array by `bodyId`.

A monotonic clamp prevents visible backwards jumps when a new snapshot arrives slightly behind the locally advanced clock.

---

## Setup guide (recommended)

## 1) Install toolchain

- Install Arduino CLI (already configured in this repo via `arduino-cli.yaml`) or Arduino IDE.
- Install ESP32 board package (`espressif:esp32`).
- Install required libraries:
  - `Adafruit GFX Library`
  - `Adafruit ST7735 and ST7789 Library`
  - `ArduinoJson`
  - `Adafruit MAX1704X`

## 2) Configure secrets

From repo root:

```bash
cp ITL_CLock/secrets.Example.h ITL_CLock/secrets.h
```

Edit `ITL_CLock/secrets.h`:

- `WIFI_SSID`
- `WIFI_PASS`

## 3) Verify board pin assumptions

Check `ITL_CLock/Config.h` for button and optional D0 pins:

- `PIN_BTN_NEXT`
- `PIN_BTN_PREV`
- `PIN_BTN_D0` (optional toggle button)

If your board wiring differs, update values.

## 4) Compile and upload (Arduino CLI example)

```bash
arduino-cli core update-index --config-file arduino-cli.yaml
arduino-cli core install esp32:esp32 --config-file arduino-cli.yaml
arduino-cli lib install "Adafruit GFX Library" "Adafruit ST7735 and ST7789 Library" "ArduinoJson" "Adafruit MAX1704X"
arduino-cli compile --config-file arduino-cli.yaml --fqbn esp32:esp32:esp32 ITL_CLock
arduino-cli upload --config-file arduino-cli.yaml --fqbn esp32:esp32:esp32 -p <PORT> ITL_CLock
```

> If your board is not generic `esp32`, replace `--fqbn` with your exact board FQBN.

---

## Operational notes and troubleshooting

- **TLS validation fails**: ensure NTP sync succeeds; cert validation needs correct UTC time.
- **No location**: geolocation endpoint can fail; previously saved location is used when available.
- **No ITL data**: verify outbound internet and API host reachability.
- **Buttons inverted/noisy**: board wiring may require pullups/pulldowns and logic inversion updates.
- **Low FPS**: animation mode intentionally increases redraw frequency.

---

## Design review (SOLID/OOP perspective)

Strengths:

- Good modular decomposition by responsibility (networking, API, display, widgets, persistence, power).
- Reasonable use of abstractions (`IPowerMonitor`) and cohesive classes (`HeaderWidget`, `TimeWidget`, `FooterWidget`).
- Clear separation of static layout constants (`UiLayout.h`) from rendering behavior.

Potential improvements:

1. **Dependency inversion**: abstract networking/API transport behind interfaces to allow easier test mocking.
2. **Testability**: move more time and Wi‑Fi globals behind injectable wrappers.
3. **Configuration ownership**: split TLS and board pin constants into distinct config headers.
4. **Model hygiene**: keep `Models.h` as pure data definitions (already mostly true).

Overall, the codebase is understandable and maintainable for embedded Arduino projects, with practical tradeoffs for constrained devices.

---

## License

No license file is currently present in the repository. Add one (for example MIT) if you plan to distribute publicly.
