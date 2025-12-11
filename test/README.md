This project is a simple ESP32 project which uses 4 LED light segments, and an audio controller to create an exiting gift opening experience. 

For this project, as fast possible when the device boots up it should:
1) start playback of the track the audio file 3 times.
2) start the LED light animation sequence in a loop that does not end.

The program should focus on getting the audio playing, and then the lights, and it should do both as fast as possible.

# LED Light Animation

The animation should have the following effects:
## Step 1: alternating lights - 5 seconds

A) On each LED light for .5 seconds:
have lights 0, 2, 4, 6 all turn off
have lights 1, 3, 5, 7 all turn on bright yellow

B) On each LED light for .5 seconds:
have lights 0, 2, 4, 6 all turn on bright yellow
have lights 1, 3, 5, 7 all turn off

Repeat. 


## Step 2: light walk arround - 10 seconds

A) Left LED on bright yellow. All other LED lights off. .25 seconds

B) Back LED on bright yellow. All other LED lights off. .25 seconds

C) Right LED on bright yellow. All other LED lights off. .25 seconds

D) Front LED on bright yellow. All other LED lights off. .25 seconds

Return to A.



## Step 3: lights fading from dim to bright - 5 seconds

A) All LED lights bright yellow fade to 10% brightness over .5 seconds
B) All LED light bright yellow .1 second

Return A


## Step 4: Side alternating lights 10 seconds

A) Left LED and Right LED on bright yellow. All other LED lights off. .25 seconds

B) Back LED and Front on bright yellow. All other LED lights off. .25 seconds

Return to A


After step 4, return to step 1. 

# Hardware
- **Microcontroller**: ESP32 DevKit C v4
- **LED Strips**: For 8-LED NeoPixel rings (configurable via `NUM_LEDS`)
  - Left LED strip DIN to GPIO 14
  - Right LED strip DIN to GPIO 27
  - Back LED strip DIN to GPIO 26
  - Front LED strip DIN to GPIO 25
- **Audio Module**: MD_YX5300 MP3 player module for siren sounds
  - YX5300 RX pin to GPIO 33
  - YX5300 TX pin to GPIO 32