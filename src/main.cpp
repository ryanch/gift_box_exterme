#include <Arduino.h>
#include <Adafruit_NeoPixel.h>
#include <MD_YX5300.h>

// ============================================================================
// HARDWARE CONFIGURATION
// ============================================================================

// GPIO Pins
#define LEFT_LED_PIN 14
#define RIGHT_LED_PIN 27
#define BACK_LED_PIN 26
#define FRONT_LED_PIN 25
#define AUDIO_RX_PIN 32
#define AUDIO_TX_PIN 33
#define LID_SWITCH_PIN 13

// LED Configuration
#define LEDS_PER_RING 8

// ============================================================================
// CONSTANTS
// ============================================================================

// Color definitions
#define BRIGHT_YELLOW 255, 255, 0
#define DIM_YELLOW 26, 26, 0
#define OFF 0, 0, 0

// ============================================================================
// GLOBAL OBJECTS
// ============================================================================

Adafruit_NeoPixel leftRing(LEDS_PER_RING, LEFT_LED_PIN, NEO_GRB + NEO_KHZ800);
Adafruit_NeoPixel rightRing(LEDS_PER_RING, RIGHT_LED_PIN, NEO_GRB + NEO_KHZ800);
Adafruit_NeoPixel backRing(LEDS_PER_RING, BACK_LED_PIN, NEO_GRB + NEO_KHZ800);
Adafruit_NeoPixel frontRing(LEDS_PER_RING, FRONT_LED_PIN, NEO_GRB + NEO_KHZ800);

MD_YX5300 mp3(Serial2);

// ============================================================================
// FREERTOS TASK HANDLES
// ============================================================================

TaskHandle_t audioTaskHandle = NULL;
TaskHandle_t ledTaskHandle = NULL;

// ============================================================================
// STATE MANAGEMENT
// ============================================================================

enum AnimationStep {
  STEP1_ALTERNATING,
  STEP2_WALK,
  STEP3_FADE,
  STEP4_SIDE_ALT
};

AnimationStep currentStep = STEP2_WALK;  // Skip STEP1_ALTERNATING
unsigned long stepStartTime = 0;
unsigned long lastUpdateTime = 0;
uint8_t subStepIndex = 0;

// Audio state
uint8_t audioPlayCount = 0;
bool audioInitialized = false;

// Lid switch state
volatile bool isLidOpen = false;
const unsigned long DEBOUNCE_DELAY = 50;  // 50ms debounce
unsigned long lastSwitchDebounceTime = 0;

// ============================================================================
// LED HELPER FUNCTIONS
// ============================================================================

void setRing(Adafruit_NeoPixel &ring, uint8_t r, uint8_t g, uint8_t b) {
  for (int i = 0; i < LEDS_PER_RING; i++) {
    ring.setPixelColor(i, ring.Color(r, g, b));
  }
}

void showAllRings() {
  leftRing.show();
  rightRing.show();
  backRing.show();
  frontRing.show();
}

void clearAllRings() {
  setRing(leftRing, OFF);
  setRing(rightRing, OFF);
  setRing(backRing, OFF);
  setRing(frontRing, OFF);
  showAllRings();
}

void setAlternatingLEDs(bool evenOn) {
  for (int i = 0; i < LEDS_PER_RING; i++) {
    if ((i % 2 == 0) == evenOn) {
      // Turn on even or odd LEDs based on evenOn
      leftRing.setPixelColor(i, leftRing.Color(BRIGHT_YELLOW));
      rightRing.setPixelColor(i, rightRing.Color(BRIGHT_YELLOW));
      backRing.setPixelColor(i, backRing.Color(BRIGHT_YELLOW));
      frontRing.setPixelColor(i, frontRing.Color(BRIGHT_YELLOW));
    } else {
      leftRing.setPixelColor(i, leftRing.Color(OFF));
      rightRing.setPixelColor(i, rightRing.Color(OFF));
      backRing.setPixelColor(i, backRing.Color(OFF));
      frontRing.setPixelColor(i, frontRing.Color(OFF));
    }
  }
  showAllRings();
}

// ============================================================================
// ANIMATION STEP FUNCTIONS
// ============================================================================

void updateStep1(unsigned long stepElapsed) {
  // Step 1: Alternating Lights - toggle every 500ms
  uint8_t newSubStep = (stepElapsed / 500) % 2;
  if (newSubStep != subStepIndex) {
    subStepIndex = newSubStep;
    setAlternatingLEDs(subStepIndex == 0); // 0=even LEDs on, 1=odd LEDs on
  }
}

void updateStep2(unsigned long stepElapsed) {
  // Step 2: Light Walk Around - cycle through rings every 250ms
  // Sequence: Left → Back → Right → Front
  uint8_t newSubStep = (stepElapsed / 250) % 4;
  if (newSubStep != subStepIndex) {
    subStepIndex = newSubStep;
    clearAllRings();

    switch (subStepIndex) {
      case 0: // Left
        setRing(leftRing, BRIGHT_YELLOW);
        break;
      case 1: // Back
        setRing(backRing, BRIGHT_YELLOW);
        break;
      case 2: // Right
        setRing(rightRing, BRIGHT_YELLOW);
        break;
      case 3: // Front
        setRing(frontRing, BRIGHT_YELLOW);
        break;
    }
    showAllRings();
  }
}

void updateStep3(unsigned long stepElapsed) {
  // Step 3: Fading Lights - 500ms fade + 100ms flash = 600ms cycle
  unsigned long cycleTime = stepElapsed % 600;

  if (cycleTime < 500) {
    // Fading phase: interpolate from bright yellow to 10% brightness
    float fadeProgress = cycleTime / 500.0;
    uint8_t brightness = 255 - (fadeProgress * 229); // 255 → 26 (10%)

    setRing(leftRing, brightness, brightness, 0);
    setRing(rightRing, brightness, brightness, 0);
    setRing(backRing, brightness, brightness, 0);
    setRing(frontRing, brightness, brightness, 0);
    showAllRings();
  } else {
    // Flash phase: bright yellow for 100ms
    setRing(leftRing, BRIGHT_YELLOW);
    setRing(rightRing, BRIGHT_YELLOW);
    setRing(backRing, BRIGHT_YELLOW);
    setRing(frontRing, BRIGHT_YELLOW);
    showAllRings();
  }
}

void updateStep4(unsigned long stepElapsed) {
  // Step 4: Side Alternating - toggle pairs every 250ms
  uint8_t newSubStep = (stepElapsed / 250) % 2;
  if (newSubStep != subStepIndex) {
    subStepIndex = newSubStep;

    if (subStepIndex == 0) {
      // Left + Right on
      setRing(leftRing, BRIGHT_YELLOW);
      setRing(rightRing, BRIGHT_YELLOW);
      setRing(backRing, OFF);
      setRing(frontRing, OFF);
    } else {
      // Front + Back on
      setRing(frontRing, BRIGHT_YELLOW);
      setRing(backRing, BRIGHT_YELLOW);
      setRing(leftRing, OFF);
      setRing(rightRing, OFF);
    }
    showAllRings();
  }
}

// ============================================================================
// ANIMATION STATE MACHINE
// ============================================================================

void transitionToStep(AnimationStep newStep) {
  clearAllRings();
  currentStep = newStep;
  stepStartTime = millis();
  subStepIndex = 0;

  Serial.print("[Core 1] Transitioning to step: ");
  Serial.println(newStep);
}

void updateAnimation() {
  unsigned long currentTime = millis();
  unsigned long stepElapsed = currentTime - stepStartTime;

  switch (currentStep) {
    // case STEP1_ALTERNATING:  // DISABLED - Skip alternating mode
    //   updateStep1(stepElapsed);
    //   if (stepElapsed >= 5000) transitionToStep(STEP2_WALK);
    //   break;

    case STEP2_WALK:
      updateStep2(stepElapsed);
      if (stepElapsed >= 10000) transitionToStep(STEP3_FADE);
      break;

    case STEP3_FADE:
      updateStep3(stepElapsed);
      if (stepElapsed >= 5000) transitionToStep(STEP4_SIDE_ALT);
      break;

    case STEP4_SIDE_ALT:
      updateStep4(stepElapsed);
      if (stepElapsed >= 10000) transitionToStep(STEP2_WALK);  // Loop back to STEP2
      break;
  }
}

// ============================================================================
// LID SWITCH MANAGEMENT
// ============================================================================

/**
 * Reads and debounces the lid switch state.
 * Returns true if state has changed (edge detected).
 * Updates the global isLidOpen variable.
 */
bool checkLidSwitch() {
  static bool rawState = false;
  static bool lastDebouncedState = false;

  bool currentRawState = (digitalRead(LID_SWITCH_PIN) == LOW); // LOW = open

  // If raw state changed, reset debounce timer
  if (currentRawState != rawState) {
    lastSwitchDebounceTime = millis();
    rawState = currentRawState;
  }

  // Check if debounce period has elapsed
  if ((millis() - lastSwitchDebounceTime) > DEBOUNCE_DELAY) {
    // State is stable, check if it changed
    if (rawState != lastDebouncedState) {
      lastDebouncedState = rawState;
      isLidOpen = rawState;
      return true; // State changed
    }
  }

  return false; // No state change
}

/**
 * Resets audio state to initial conditions.
 * Stops playback and resets play counter.
 */
void resetAudioState() {
  mp3.playStop();
  audioPlayCount = 0;
  Serial.println("[Audio] State reset - playback stopped");
}

/**
 * Resets LED animation to initial conditions.
 * Clears all rings and restarts from Step 1.
 */
void resetLEDState() {
  clearAllRings();
  currentStep = STEP2_WALK;  // Skip STEP1_ALTERNATING
  stepStartTime = millis();
  subStepIndex = 0;
  Serial.println("[LED] State reset - animation cleared");
}

/**
 * Starts audio playback from the beginning.
 */
void startAudioPlayback() {
  if (audioInitialized) {
    mp3.playTrack(1);
    audioPlayCount = 1;
    Serial.println("[Audio] Started - Play count: 1/3");
  }
}

/**
 * Starts LED animation from Step 1.
 */
void startLEDAnimation() {
  currentStep = STEP2_WALK;  // Skip STEP1_ALTERNATING
  stepStartTime = millis();
  subStepIndex = 0;
  Serial.println("[LED] Animation started from Step 2 (Walk)");
}

// ============================================================================
// FREERTOS TASKS
// ============================================================================

void audioTask(void *parameter) {
  // Initialize audio (runs on Core 0)
  Serial.println("[Core 0] Initializing audio...");

  // Initialize hardware serial for MP3 module
  Serial2.begin(9600, SERIAL_8N1, AUDIO_RX_PIN, AUDIO_TX_PIN);

  // Initialize MP3 module
  mp3.begin();

  // Set volume (0-30)
  mp3.volume(25);

  audioInitialized = true;
  Serial.println("[Core 0] Audio initialized (waiting for lid open)");

  // Wait for lid to open before starting playback
  while (!isLidOpen) {
    checkLidSwitch();
    vTaskDelay(10 / portTICK_PERIOD_MS);
  }

  // Lid is open, start playback
  startAudioPlayback();

  // Main audio loop
  while (true) {
    // Read lid switch state (updates isLidOpen)
    checkLidSwitch();

    // Check lid switch state
    if (!isLidOpen) {
      // Lid closed - stop audio and wait
      if (audioPlayCount > 0) {
        resetAudioState();
      }

      // Wait for lid to reopen
      while (!isLidOpen) {
        checkLidSwitch();
        vTaskDelay(10 / portTICK_PERIOD_MS);
      }

      // Lid reopened - restart playback
      startAudioPlayback();
    }

    // Only check MP3 status if lid is open and we haven't finished 3 plays
    if (isLidOpen && audioPlayCount < 3) {
      // Check for messages from MP3 module
      if (mp3.check()) {
        const MD_YX5300::cbData *status = mp3.getStatus();

        // Check if track has ended
        if (status->code == MD_YX5300::STS_FILE_END && audioPlayCount < 3) {
          mp3.playTrack(1);
          audioPlayCount++;

          Serial.print("[Core 0] Audio play count: ");
          Serial.print(audioPlayCount);
          Serial.println("/3");
        }
      }
    }

    // FreeRTOS delay (allows task switching)
    vTaskDelay(10 / portTICK_PERIOD_MS);
  }
}

void ledTask(void *parameter) {
  // Initialize LEDs (runs on Core 1)
  Serial.println("[Core 1] Initializing LEDs...");

  leftRing.begin();
  rightRing.begin();
  backRing.begin();
  frontRing.begin();

  clearAllRings();
  Serial.println("[Core 1] LEDs initialized (waiting for lid open)");

  // Wait for lid to open before starting animation
  while (!isLidOpen) {
    checkLidSwitch();
    vTaskDelay(10 / portTICK_PERIOD_MS);
  }

  // Lid is open, start animation
  startLEDAnimation();

  // Main animation loop
  while (true) {
    // Read lid switch state (updates isLidOpen)
    checkLidSwitch();

    // Check lid switch state
    if (!isLidOpen) {
      // Lid closed - stop animation and wait
      resetLEDState();

      // Wait for lid to reopen
      while (!isLidOpen) {
        checkLidSwitch();
        vTaskDelay(10 / portTICK_PERIOD_MS);
      }

      // Lid reopened - restart animation
      startLEDAnimation();
    }

    // Only update animation if lid is open
    if (isLidOpen) {
      updateAnimation();
    }

    // FreeRTOS delay (allows task switching)
    vTaskDelay(10 / portTICK_PERIOD_MS);
  }
}

// ============================================================================
// SETUP AND LOOP
// ============================================================================

void setup() {
  // Initialize serial monitor for debugging
  Serial.begin(9600);
  delay(100);
  Serial.println("\n\n=================================");
  Serial.println("Gift Box Starting (Dual-Core)...");
  Serial.println("=================================");

  // Configure lid switch pin
  pinMode(LID_SWITCH_PIN, INPUT_PULLUP);
  Serial.println("✓ Lid switch configured on GPIO 13");

  // Read initial lid state (inverted logic: LOW = open)
  isLidOpen = (digitalRead(LID_SWITCH_PIN) == LOW);

  Serial.print("✓ Initial lid state: ");
  Serial.println(isLidOpen ? "OPEN (playing)" : "CLOSED (stopped)");

  // Create audio task on Core 0
  xTaskCreatePinnedToCore(
    audioTask,          // Task function
    "AudioTask",        // Task name
    4096,               // Stack size (bytes)
    NULL,               // Task parameter
    1,                  // Priority (1 = normal)
    &audioTaskHandle,   // Task handle
    0                   // Core 0 (protocol CPU)
  );

  // Create LED task on Core 1
  xTaskCreatePinnedToCore(
    ledTask,            // Task function
    "LEDTask",          // Task name
    4096,               // Stack size (bytes)
    NULL,               // Task parameter
    1,                  // Priority (1 = normal)
    &ledTaskHandle,     // Task handle
    1                   // Core 1 (application CPU)
  );

  Serial.println("✓ Tasks created on both cores");
  Serial.println("=================================\n");
}

void loop() {
  // Empty - FreeRTOS scheduler handles everything
  // Keep minimal delay to prevent watchdog issues
  vTaskDelay(1000 / portTICK_PERIOD_MS);
}
