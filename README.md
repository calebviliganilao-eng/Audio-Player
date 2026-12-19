# ESP32-S3-Box Lite Audio Player — LVGL & ESP-IDF

[Hardware photos of the ESP32 DevKit V1 / MP3-TF UART build](docs/hardware-photos.md).


A visual audio player built with **ESP32-S3-Box Lite**, **ESP-IDF**, and **LVGL** (designed with **SquareLine Studio**). Navigate through a playlist of animal sounds and images stored in **SPIFFS**, play/pause MP3 audio, and adjust or mute the volume using the devkit's physical buttons with real-time visual feedback on the LCD.

> For detailed class architecture, SquareLine Studio UI steps, SPIFFS metadata, C++ APIs, troubleshooting, and future ideas, see [Documentation](docs/DOCUMENTATION.md).

---

## Features

- **Playlist Navigation:** Browse forward and backward through audio tracks stored in flash (`spiffs/`), updating the animal image and title on the LCD automatically.
- **Audio Playback Control:** Play/pause MP3 audio with dynamic button labels (`Play` / `Pause`).
- **Volume Control:** Increase, decrease (in steps of `10`), or mute/unmute the volume with a visual progress bar.
- **Dual-Mode Button Control:** Double-click the middle button to toggle focus between **Playlist Control** and **Volume Control**. The active control highlights in **red**.
- **Graphical UI (LVGL):** Designed in SquareLine Studio and rendered on the ESP32-S3-Box Lite 320×240 LCD display.

---

## Hardware & Software Requirements

### Hardware
- **1× ESP32-S3-Box Lite** (no touchscreen — controlled via the 3 front physical buttons)

### Software & Tools
- **Visual Studio Code** & **ESP-IDF** command-line tools (`idf.py`)
- **SquareLine Studio** (optional — UI files are already exported in `main/`)
- Reference repository: `https://github.com/PacktPublishing/Developing-IoT-Projects-with-ESP32-2nd-edition/tree/main/ch5/audio_player`

---

## Button Controls

| Button | Playlist Mode (Default) | Volume Mode |
| :--- | :--- | :--- |
| **Left Button** | Previous Track | Volume Down (`-10`) |
| **Middle Button (Click)** | Play / Pause | Mute / Unmute |
| **Middle Button (Double-Click)** | Switch to **Volume Mode** (bar turns red) | Switch to **Playlist Mode** (Play button turns red) |
| **Right Button** | Next Track | Volume Up (`+10`) |

---

## Repository Structure

```text
.
├── README.md
├── docs/
│   └── DOCUMENTATION.md
├── CMakeLists.txt
├── partitions.csv            # 1 MB factory app + 3 MB SPIFFS storage partition
├── sdkconfig                 # Flash size, LVGL FS letter ('S'), SPIRAM, etc.
├── gui_design/               # SquareLine Studio project & icon assets
├── spiffs/
│   ├── info.json             # Playlist metadata (animal name, .mp3, .png)
│   ├── dog.mp3 / dog.png
│   ├── donkey.mp3 / donkey.png
│   ├── goose.mp3 / goose.png
│   └── sheep.mp3 / sheep.png
└── main/
    ├── CMakeLists.txt
    ├── audio_player.cpp      # app_main entry point
    ├── AppAudio.hpp          # Audio playback, mute & volume control
    ├── AppButton.hpp         # Button event queue & callbacks
    ├── AppNav.hpp            # JSON playlist parser & navigation
    ├── AppUi.hpp             # LVGL task, event handling & UI updates
    ├── json.hpp              # nlohmann-json single-header library
    └── ui*.c / ui*.h         # SquareLine Studio generated UI files
```

---

## Quick Start

1. **Activate ESP-IDF:**
   
```bash
   source $HOME/esp/esp-idf/export.sh
   
```
2. **Verify Project Files:**
   - Ensure `EXTRA_COMPONENT_DIRS` in the root `CMakeLists.txt` points to the `components/` directory containing the ESP32-S3-Box Lite BSP.
   - Confirm `partitions.csv`, `sdkconfig`, and the `spiffs/` folder are present in the project root.
3. **Build, Flash & Monitor:**
   
```bash
   idf.py erase-flash clean flash monitor
   
```
   *(If you modify `CMakeLists.txt`, `sdkconfig`, or `partitions.csv` and hit issues, run `idf.py erase-flash fullclean flash monitor`.)*

---

## Testing

1. Press the **middle button** to play the dog sound; press again to pause.
2. Confirm the button label automatically returns to **`Play`** when playback finishes.
3. Press the **left** and **right** buttons to cycle through animals and confirm the image and label update.
4. **Double-click** the middle button to focus the **volume bar** (turns red), then adjust or mute the volume.
5. **Double-click** again to return to **playlist mode** and play a sound to verify the new volume level.

---
