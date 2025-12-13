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

### GPIO Pin Assignments
**LED Strips** (as defined in src/main.cpp):
- **GPIO 14**: Left LED strip DIN
- **GPIO 27**: Right LED strip DIN
- **GPIO 26**: Back LED strip DIN
- **GPIO 25**: Front LED strip DIN

**Audio Module**:
- **GPIO 32**: YX5300 RX pin (receives from ESP32 TX - Serial2 TX)
- **GPIO 33**: YX5300 TX pin (sends to ESP32 RX - Serial2 RX)

**Lid Switch**:
- **GPIO 13**: Lid switch input (INPUT_PULLUP mode, active LOW)
  - Lid closed (switch open) = HIGH = music/LEDs stopped
  - Lid open (switch connects to GND) = LOW = music/LEDs playing

**LED Configuration**: Currently configured for 8 LEDs per ring (`LEDS_PER_RING = 8`), though hardware supports 16 LEDs per ring. The Wokwi simulation uses 16-LED rings, but code uses only 8.

### Dependencies
From `platformio.ini`:
- Adafruit NeoPixel library (^1.15.1)
- MD_YX5300 library (^1.3.1) for MP3 playback

## Animation Sequence Requirements

The program is controlled by a lid switch on GPIO 13. When the lid is opened (switch closed to GND), audio and LED animations start immediately. When closed, both stop and reset.

**Playback Behavior**:
- **Lid closed**: System initialized but waiting; no audio or LEDs
- **Lid opens**: Audio plays 3 times, LEDs loop indefinitely
- **Lid closes during playback**: Immediate stop; audio counter resets to 0
- **Lid reopens**: Fresh restart (audio from play 1, LEDs from Step 1)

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
Each of the 4 LED rings has LEDs indexed starting from 0. Currently configured for 8 LEDs (0-7) per ring via `LEDS_PER_RING = 8` constant in main.cpp.

## Code Architecture

### Dual-Core FreeRTOS Design
The application leverages ESP32's dual-core architecture using FreeRTOS tasks:

**Core 0 (Protocol CPU)** - Audio Task:
- Initializes Serial2 (9600 baud) for YX5300 MP3 module communication
- Polls lid switch state via `checkLidSwitch()` every 10ms
- When lid opens: starts audio playback (plays track 1 three times)
- When lid closes: immediately stops playback via `mp3.playStop()`, resets counter
- Monitors MD_YX5300 status messages for track completion

**Core 1 (Application CPU)** - LED Task:
- Initializes all 4 NeoPixel LED rings
- Polls lid switch state via `checkLidSwitch()` every 10ms
- When lid opens: starts 4-step animation state machine from Step 1
- When lid closes: immediately clears all LEDs, resets animation state
- Updates LED patterns based on animation step timing when lid is open

**Main Loop**: Empty except for 1-second watchdog delay; FreeRTOS scheduler handles all execution.

### Lid Switch Control Mechanism
Both tasks use **polling-based approach** to monitor lid state:
- `checkLidSwitch()` reads GPIO 13 and updates global `isLidOpen` flag
- 50ms debouncing prevents false triggers from mechanical switch bounce
- Both tasks call `checkLidSwitch()` every 10ms in their main loops and wait loops
- Response latency: ~10-110ms (adequate for physical lid opening)
- Tasks block in wait loops when lid is closed, resuming when opened

### Animation State Machine
The LED animation is managed via an `AnimationStep` enum with timing-driven state transitions:
- Each step tracks elapsed time since step start (`stepStartTime`)
- Step-specific update functions handle pattern rendering
- Automatic transitions occur when step duration completes
- Steps loop indefinitely: STEP1 → STEP2 → STEP3 → STEP4 → STEP1

### File Structure
- `src/main.cpp`: Complete application implementation (audio + LED control)
- `platformio.ini`: Project configuration and dependencies
- `diagram.json`: Wokwi hardware simulation wiring diagram
- `wokwi.toml`: Wokwi simulator configuration pointing to compiled firmware
- `test/README.md`: Original animation requirements specification
