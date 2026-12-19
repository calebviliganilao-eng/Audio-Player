# Documentation — Audio Player (ESP32-S3-Box Lite, ESP-IDF & LVGL)

## 1. Project Overview

This project implements a standalone visual **Audio Player** on the **ESP32-S3-Box Lite** using **ESP-IDF** and **LVGL** (Light and Versatile Embedded Graphics Library). Because the ESP32-S3-Box Lite has no touchscreen, all navigation and volume controls are driven by the three physical front buttons, with full visual feedback rendered on the 320×240 LCD display.

Multimedia assets (`.mp3` audio files, `.png` images) and a JSON metadata file (`info.json`) are stored in a **3 MB SPIFFS** flash partition.

### Reference Resources

* Project repository: `https://github.com/PacktPublishing/Developing-IoT-Projects-with-ESP32-2nd-edition/tree/main/ch5/audio_player`
* GUI design & assets: `ch5/audio_player/gui_design`
* Generated UI files: `ch5/audio_player/main`
* SPIFFS media files: `ch5/audio_player/spiffs`
* LVGL themes reference: `https://docs.lvgl.io/latest/en/html/overview/style.html#themes`

---

## 2. System Architecture

### Core Classes & Responsibilities

```text
                +------------------+
                |    AppButton     |
                |  init()          |
                |  getEventQueue() |
                +--------+---------+
                         ^
                         | (uses)
+------------------+     |     +------------------+
|     AppAudio     |<----+---->|      AppNav      |
|  init()          |     |     |  init()          |
|  getEventQueue() |   AppUi   |  getCurrent()    |
|  mute()          |           |  next() / prev() |
|  togglePlay()    |           +------------------+
|  volumeUp()      |
|  volumeDown()    |
+------------------+
```

* **`AppButton` (`main/AppButton.hpp`):** Registers callbacks with the ESP32-S3-Box Lite Board Support Package (BSP) for button press, release, single-click, and double-click events, forwarding them to a FreeRTOS event queue.
* **`AppAudio` (`main/AppAudio.hpp`):** Initializes the I2S audio player and codec, manages playback (`play` / `pause` / `resume`), handles muting and volume steps (`0–100`), and publishes audio state changes (`PLAYING` / `STOPPED`) to a FreeRTOS queue.
* **`AppNav` (`main/AppNav.hpp`):** Parses `/spiffs/info.json` using `nlohmann-json` into a vector of `Animal_t` records and tracks the active index with wrap-around `next()` / `prev()` navigation.
* **`AppUi` (`main/AppUi.hpp`):** Owns the LVGL rendering loop (`lvglTask`), monitors button and audio event queues via dedicated FreeRTOS tasks, guards LVGL access with a static `std::mutex`, toggles active focus between playlist and volume modes, and updates UI widgets.

---

## 3. UI Design (SquareLine Studio)

Target board preset in SquareLine Studio: **Espressif → ESP-BOX** (320×240, 16-bit color, LVGL 8.2/8.3).

### Widgets & Assets

* **Volume Control (Top):** Two `Imgbutton` widgets (`down-f.png` / `down-w.png`, `up-f.png` / `up-w.png`) flanking a `Bar` widget (`ui_barVolume`, range `0–100`, initial value `50`).
* **Media Display (Center):** A `128×128` `Image` widget (`ui_imgAnimal`) and a `Label` widget (`ui_txtAnimal`, font `montserrat 24`).
* **Playlist Control (Bottom):** Two `Imgbutton` widgets (`prev-f.png` / `prev-w.png`, `next-f.png` / `next-w.png`) flanking a `Button` (`ui_btnPlay`) containing a `Label` (`ui_txtPlayButton`).

### Focus Event Callbacks (`main/ui_events.c`)

* **`play_focused(lv_event_t *e)`:** Sets `ui_barVolume` indicator to blue (`0x4C93F4`) and `ui_btnPlay` background to red (`0xFF0000`).
* **`volume_focused(lv_event_t *e)`:** Sets `ui_btnPlay` background to blue (`0x4C93F4`) and `ui_barVolume` indicator to red (`0xFF0000`).

---

## 4. ESP-IDF Project Configuration

### Partition Table (`partitions.csv`)

```csv
# Name,   Type, SubType, Offset,  Size,   Flags
nvs,      data, nvs,     0x10000, 0x6000,
phy_init, data, phy,     ,        0x1000,
factory,  app,  factory, ,        1M,
storage,  data, spiffs,  ,        3M,
```

### Root `CMakeLists.txt`

```cmake
cmake_minimum_required(VERSION 3.5)
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
set(EXTRA_COMPONENT_DIRS ../../components)
add_compile_options(-fdiagnostics-color=always -Wno-write-strings -Wno-unused-variable)
project(audio_player)
```

### `main/CMakeLists.txt`

Registers `audio_player.cpp`, all generated `ui*.c` files, and flashes the `../spiffs` directory directly into the `storage` partition:

```cmake
idf_component_register(SRCS
    audio_player.cpp
    ui.c
    ui_events.c
    ui_helpers.c
    ui_img_1258062811.c
    ui_img_1258080204.c
    ui_img_1310788941.c
    ui_img_1310804284.c
    ui_img_1552218578.c
    ui_img_1552235971.c
    ui_img_603081905.c
    ui_img_603097248.c
    INCLUDE_DIRS ".")
spiffs_create_partition_image(storage ../spiffs FLASH_IN_PROJECT)
```

### LVGL Filesystem Drive Letter (`sdkconfig`)

LVGL requires a drive letter prefix for filesystem image paths (`"S:/spiffs/" + filename`). Set `CONFIG_LV_FS_POSIX_LETTER` to **`83`** (ASCII `'S'`) in `sdkconfig` or via `idf.py menuconfig` under:

* **`(Top) → LVGL configuration → 3rd Party Libraries`**

### Playlist Metadata (`spiffs/info.json`)

```json
[
  { "animal": "Dog",    "audio": "dog.mp3",    "image": "dog.png" },
  { "animal": "Donkey", "audio": "donkey.mp3", "image": "donkey.png" },
  { "animal": "Goose",  "audio": "goose.mp3",  "image": "goose.png" },
  { "animal": "Sheep",  "audio": "sheep.mp3",  "image": "sheep.png" }
]
```

---

## 5. Software API & Threading Details

### FreeRTOS Tasks (Created in `AppUi::init()`)

| Task Name | Function | Stack Size | Priority | Core | Responsibility |
| :--- | :--- | :---: | :---: | :---: | :--- |
| `lvgl` | `lvglTask` | `6 * 1024` | `3` | `0` | Calls `lv_task_handler()` every `10 ms` under `m_ui_access` mutex |
| `btn_evt` | `buttonEventTask` | `3 * 1024` | `3` | Any | Blocks on `AppButton` queue and invokes `handleButtonEvent()` |
| `audio_evt` | `audioEventTask` | `3 * 1024` | `3` | Any | Blocks on `AppAudio` queue and updates `ui_txtPlayButton` (`Play`/`Pause`) |

### `app_main()` Initialization Flow (`main/audio_player.cpp`)

1. `bsp_board_init()` — Initializes ESP32-S3-Box Lite peripherals.
2. `bsp_board_power_ctrl(POWER_MODULE_AUDIO, true)` — Powers on the audio module.
3. `bsp_spiffs_init("storage", "/spiffs", 10)` — Mounts the SPIFFS storage partition.
4. `m_app_btn.init()` — Creates button queue and registers BSP callbacks (`BOARD_BTN_ID_PREV`, `BOARD_BTN_ID_NEXT`, `BOARD_BTN_ID_ENTER`).
5. `m_app_audio.init(audio_mute_function)` — Configures I2S port `I2S_NUM_0`, registers `audio_player_callback`, sets initial volume to `50`, and creates the audio event queue.
6. `m_app_ui.init(&m_app_btn, &m_app_audio)` — Initializes LVGL, UI, `AppNav`, focuses `ui_btnPlay`, sets volume bar range/value, displays the first animal, turns on LCD backlight, and spawns the three FreeRTOS tasks.

---

## 6. Test Plan & Expected Results

| Test Case | Action | Expected Result |
| :--- | :--- | :--- |
| **TC-01: Play / Pause** | Press middle button | Plays `dog.mp3`, label changes to `Pause`; press again to pause |
| **TC-02: Auto-Reset Label** | Wait for playback to finish | Button label automatically returns to `Play` |
| **TC-03: Playlist Navigation** | Press left/right buttons | Cycles through `Dog`, `Donkey`, `Goose`, `Sheep`; image & label update |
| **TC-04: Focus Toggle** | Double-click middle button | Focus switches to volume bar; bar indicator turns **red** |
| **TC-05: Volume Adjust & Mute** | Press left/right (or single-click middle) in Volume mode | Volume changes by `±10` (or mutes/unmutes); bar updates immediately |
| **TC-06: Verify Volume** | Double-click middle button, play audio | Returns to playlist mode and plays audio at the updated volume |

---

## 7. Troubleshooting

* **Missing BSP Components:** Verify `EXTRA_COMPONENT_DIRS` in the root `CMakeLists.txt` points to the folder containing the ESP32-S3-Box Lite BSP components.
* **SPIFFS / Partition Issues:** Ensure `partitions.csv` is included in the project root and `sdkconfig` matches the flash size, SPIRAM, and LVGL settings from the repository.
* **Stale Configuration:** After editing `CMakeLists.txt`, `sdkconfig`, or `partitions.csv`, perform a full clean flash:

  ```bash
  idf.py erase-flash fullclean flash monitor
  ```

---

## 8. Suggested Enhancements

* Replace **SPIFFS** with **LittleFS**.
* Preload `.png` images into **PSRAM** at startup for faster rendering.
* Add an **LDR** ambient light sensor to switch between light/dark **LVGL themes** automatically.
* Persist the last volume level and track index in **NVS**.
* Add two **touch sensors** to navigate the playlist.
* Play a short **beep sound** when adjusting the volume level.