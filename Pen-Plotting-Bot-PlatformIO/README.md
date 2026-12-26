# Pen-Plotting Bot for PlatformIO

Open this folder in PlatformIO for VS Code. The ESP32 runs the motor controller, servo, web dashboard and drawing routine. Your computer converts images to coordinates before upload.

## Build and run

1. Edit include/network_config.h with your Wi-Fi name and password. Use an empty password for an open network. The computer must be able to reach the ESP32 on this network.
2. Connect the original classic ESP32 by USB. In PlatformIO choose Build, then Upload. This replaces the running MicroPython firmware. Back up any custom scripts on the board first. The dashboard is embedded in the upload.
3. Open Serial Monitor at 115200 baud. Press EN on the board and open the printed IP address in your browser.
4. With the carriage clear to move, select Auto-Home. Check that X and then Y travel toward their switches. Select Draw Image Path for the bundled two-shape sample, or Circle Demo for the 50-segment circle from script.py. Both lift the pen before traveling to their first point. The image path returns to the origin after its last stroke.

From a PlatformIO terminal the equivalent commands are:

    pio run
    pio run -t upload
    pio device monitor -b 115200

## Draw an image

From this project directory on your computer:

    python -m pip install numpy opencv-python
    python tools/export_path.py images/Duke_Athletics_logo.webp

The exporter runs edge_detection.py, orders and smooths points with path_opt.py, flips the image Y axis and scales to A4 with 10 mm margins. You can substitute images/anthropic.webp or your own image. The plotter accepts X up to 203.2 mm and Y up to 292.1 mm. Out-of-range paths are rejected when selected. Rebuild and upload after changing the path. Use python tools/export_path.py --sample to restore the bundled sample.

## Dashboard controls

Jog uses the original 0.2 mm step unit. Coordinates display in millimeters after each axis finds its switch. Stop lifts the pen, disables both drivers and pauses the active job. Enable Motors resumes it, assuming the carriage stayed in place while disabled. Press EN to abandon the job and restart with an unknown position. If homing reaches the travel limit without finding a switch, inspect the switch and direction, then enable and home again.

## Firmware map

| Original ESP32 file | PlatformIO equivalent |
| --- | --- |
| boot.py and network.txt | setup() in src/main.cpp and include/network_config.h |
| bot.py and servo.py | src/motion.cpp and include/motion.h |
| main.py | HTTP handlers and loop() in src/main.cpp |
| script.py | Circle demo and generated drawing playback in src/main.cpp |
| interface.html | web/interface.html |

The original step/direction/enable pins are X 25/33/32 and Y 19/21/18. The active-low limit inputs are GPIO 12 and 13, with the original external switch bias. Servo PWM uses GPIO 27 at 50 Hz. Startup sets 45 degrees, pen-up uses 60 degrees and pen-down releases PWM. Each individual pulse advances 0.025 mm with the original 1/8 microstepping. Firmware services motion incrementally between dashboard requests.

Based on the MIT-licensed Pen-Plotting-Bot repository by Srinath Iyer. See LICENSE.
