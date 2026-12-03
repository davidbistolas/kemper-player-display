# kemper-player-display
## An Open Source Display for the Kemper Player. 


# Hardware: 
[Waveshare ESP32-S3-LCD-1.47](https://docs.waveshare.com/ESP32-S3-LCD-1.47?variant=ESP32-S3-LCD-1.47)

## Overview

My ONLY complaint with the Kemper Player, coming from a Kemper Rack + Footswitch owner - is the lack of a display to tell me what rig and fx are engaged. We'll solve that with this tiny touchscreen, which will be treated as a USB MIDI device when plugged into the Kemper, to query (on rig change) what fx are enabled/disabled across all of the slots in my Level 3 Player. 

There are commerical solutions for this, but they're either prohibitvely expensive (for what it is), out of stock, or would get buried in customs fees - and lets face it, the government gets enough of our money. 

I'm using the ESP32-S3-LCD-1.47 because 
1. It's cheap, at around [$20.00 directly from waveshare](https://www.waveshare.com/esp32-s3-touch-lcd-1.47.htm) or around $30 from Amazon. 

2. It's small, and I don't have much room on my pedalboard for something so frivilous. 

The UI was built in Squareline Studio. Code help from Claude. 

We'll be targeting version 14.2 of the Kemper midi spec. 

More details to come!
