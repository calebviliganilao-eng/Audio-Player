# Audio Player

ESP32 DevKit V1 / WROOM-32 controls an MP3-TF-16P V3.0 over UART. The module reads the microSD in its own slot. The SSD1306 OLED displays the selected track, cover and timer.

## Wiring

| ESP32 | Module |
|---|---|
| GPIO17 (TX2) | MP3-TF RX through 1 kΩ |
| GPIO16 (RX2) | MP3-TF TX |
| GND | MP3-TF GND |
| GPIO21 | OLED SDA |
| GPIO22 | OLED SCL |
| 3V3 / GND | OLED VCC / GND |
| GPIO32 / 33 / 14 | Left / middle / right buttons, each to GND |

Power MP3-TF VCC only at the voltage verified for your exact board. Connect the speaker across SPK1 and SPK2. Neither speaker lead connects to GND. Keep the previously overheated SPI SD reader disconnected.

## Build and upload

Install VS Code with PlatformIO. In the project terminal run

```powershell
pio run -e esp32doit-devkit-v1
pio run -e esp32doit-devkit-v1 -t upload --upload-port COM3
pio device monitor -p COM3 -b 115200
```

Change COM3 to the actual port. Stop the monitor with Ctrl+C before uploading.

## Tracks

The four titles, durations and monochrome covers are embedded in `include/track_metadata.hpp` and `include/track_covers.hpp`. They map to MP3-TF track numbers. The UART does not return filenames or total durations. Match the module's actual playback order to the metadata.

To inspect MP3 tags and durations on a mounted card, install `mutagen==1.47.0` and run `python tools/inspect_card_music.py E:/`. Confirm playback order separately.

## PlatformIO verification

Run these commands from the project folder. The native tests require a C++ compiler.

```powershell
pio test -e native_tests
pio check
pio run
```

All seven native tests passed. Static analysis passed with dependency warnings, and the firmware built for the ESP32 DevKit V1.

![Screenshot of PlatformIO results showing seven passing tests, a passing static check, and a successful ESP32 build](docs/platformio-results.png)
