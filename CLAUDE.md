# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project Overview

This is an ESP32-based gift box project that creates an exciting unboxing experience using synchronized LED animations and audio playback. The device uses 4 NeoPixel LED rings (16 LEDs each) positioned on Left, Right, Front, and Back sides, controlled by an ESP32 DevKit C v4 microcontroller with an MD_YX5300 MP3 player module.

## Build and Development Commands

This project uses PlatformIO for build management.

### Basic Commands
- **Build**: `pio run`
- **Upload to device**: `pio run --target upload`
- **Monitor serial output**: `pio run --target monitor`
- **Build and upload**: `pio run --target upload --target monitor`
- **Clean build files**: `pio run --target clean`

### Wokwi Simulation
The project includes Wokwi simulation support configured in `wokwi.toml`. The simulation uses 4 LED rings with hardware connections defined in `diagram.json`.

## Hardware Architecture

### GPIO Pin Assignments (from diagram.json)
- **GPIO 25**: Front LED strip DIN (ring4)
- **GPIO 26**: Right LED strip DIN (ring1)
- **GPIO 27**: Back LED strip DIN (ring3)
- **GPIO 14**: Left LED strip DIN (ring2)
- **GPIO 32**: YX5300 audio module TX pin
- **GPIO 33**: YX5300 audio module RX pin

Each LED ring has 16 NeoPixel LEDs, all powered from ESP32 5V and GND pins.

### Dependencies
From `platformio.ini`:
- Adafruit NeoPixel library (^1.15.1)
- MD_YX5300 library (^1.3.1) for MP3 playback

## Animation Sequence Requirements

The program prioritizes audio playback first, then LED animations, both starting as quickly as possible after boot. Audio track plays 3 times, while LED animation loops indefinitely.

### 4-Step LED Animation Loop (from test/README.md)

**Step 1: Alternating Lights (5 seconds)**
- Alternates between even LEDs (0,2,4,6) and odd LEDs (1,3,5,7) in bright yellow
- Each state lasts 0.5 seconds

**Step 2: Light Walk Around (10 seconds)**
- Single LED ring lights up in sequence: Left → Back → Right → Front
- Each position lasts 0.25 seconds

**Step 3: Fading Lights (5 seconds)**
- All LEDs fade from bright yellow to 10% brightness over 0.5 seconds
- Brief 0.1 second bright yellow flash between fades

**Step 4: Side Alternating Lights (10 seconds)**
- Alternates between Left+Right LEDs and Front+Back LEDs
- Each pair lasts 0.25 seconds

After Step 4, the animation returns to Step 1 and loops continuously.

### LED Index Convention
Each of the 4 LED rings has 16 LEDs indexed 0-15. The code currently references LED indices 0-7 in the requirements, suggesting either 8-LED configuration or that only half of each 16-LED ring is used.

## Code Structure

The project follows standard PlatformIO/Arduino structure:
- `src/main.cpp`: Main application code (currently contains boilerplate)
- `include/`: Header files
- `lib/`: Custom libraries
- `.pio/`: Build output directory (generated)
- `platformio.ini`: Project configuration and dependencies
