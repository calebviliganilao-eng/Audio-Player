#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_SSD1306.h>
#include <cstring>

#include "buttons.hpp"
#include "pins.hpp"
#include "playback.hpp"
#include "player_controls.hpp"
#include "track_metadata.hpp"
#include "track_covers.hpp"

namespace {
using namespace player;

Controls controls(0);
Adafruit_SSD1306 oled(128, 64, &Wire, -1);
Debounce leftButton, middleButton, rightButton;
MiddleButton middleClicks;
bool oledReady = false, audioReady = false, dirty = true;
bool leftDown = false, rightDown = false;
size_t activeTrack = 0;
unsigned trackCount = 0;
const char* notice = nullptr;

void textAt(int x, int y, const char* text) {
    oled.setCursor(x, y);
    oled.print(text);
}

void startupStatus(const char* message) {
    Serial.println(message);
    Serial.flush();
    if (!oledReady) return;
    oled.clearDisplay();
    textAt(0, 0, message);
    oled.display();
}

void buttonSymbol(int x, int y, char symbol, bool pressed) {
    if (pressed) oled.fillRect(x - 2, y - 1, 11, 10, SSD1306_WHITE);
    oled.setTextColor(pressed ? SSD1306_BLACK : SSD1306_WHITE);
    oled.setCursor(x, y);
    oled.write(symbol);
    oled.setTextColor(SSD1306_WHITE);
}

void draw() {
    dirty = false;
    if (!oledReady) return;
    oled.clearDisplay();
    if (!controls.has_selection()) {
        textAt(0, 0, notice ? notice : "No MP3 tracks");
        textAt(0, 20, "Insert card in");
        textAt(0, 32, "MP3-TF slot");
        oled.display();
        return;
    }

    const bool volumeMode = controls.mode() == Mode::volume;
    char label[64];
    if (volumeMode) {
        textAt(0, 0, "VOLUME");
        textAt(96, 0, controls.muted() ? "MUTE" : "SET");
        snprintf(label, sizeof label, "%u%%", controls.output_volume());
        oled.setTextSize(2);
        textAt((128 - int(strlen(label)) * 12) / 2, 14, label);
        oled.setTextSize(1);
        oled.drawRect(10, 36, 108, 8, SSD1306_WHITE);
        oled.fillRect(11, 37, 106U * controls.output_volume() / 100, 6, SSD1306_WHITE);
        buttonSymbol(4, 55, '-', leftDown);
        buttonSymbol(118, 55, '+', rightDown);
        const char* muteLabel = controls.muted() ? "UNMUTE" : "MUTE";
        textAt((128 - int(strlen(muteLabel) * 6)) / 2, 55, muteLabel);
        oled.display();
        return;
    }

    const size_t selected = controls.selection();
    const bool showingPlayback = playbackState() != Playback::idle && selected == activeTrack;
    const bool known = selected < knownTrackCount;
    const uint32_t durationMs = known ? trackMetadata[selected].durationMs : 0;
    const unsigned duration = (durationMs + 500U) / 1000U;
    const char* stateLabel = showingPlayback && playbackState() == Playback::playing ? "PLAYING" :
                             showingPlayback && playbackState() == Playback::paused ? "PAUSED" : "READY";
    textAt(0, 0, stateLabel);
    snprintf(label, sizeof label, "VOL %u%%", controls.output_volume());
    textAt(128 - int(strlen(label) * 6), 0, label);
    if (known) snprintf(label, sizeof label, "%s", trackMetadata[selected].title);
    else snprintf(label, sizeof label, "Track %04u", unsigned(selected + 1));
    if (known && selected < sizeof(trackCovers) / sizeof(trackCovers[0])) {
        oled.drawBitmap(0, 12, trackCovers[selected], 48, 40, SSD1306_WHITE);
    } else {
        oled.drawRect(0, 12, 48, 40, SSD1306_WHITE);
        textAt(9, 28, "MUSIC");
    }
    if (strlen(label) > 12) {
        char firstLine[13];
        snprintf(firstLine, sizeof firstLine, "%.12s", label);
        textAt(53, 12, firstLine);
        textAt(53, 21, label + 12);
    } else {
        textAt(53, 15, label);
        snprintf(label, sizeof label, "TRACK %u/%u", unsigned(selected + 1), trackCount);
        textAt(53, 25, label);
    }
    const uint32_t elapsedMs = showingPlayback ? playbackElapsedMilliseconds() : 0;
    const unsigned elapsed = (elapsedMs + 500U) / 1000U;
    snprintf(label, sizeof label, "%02u:%02u", elapsed / 60, elapsed % 60);
    textAt(53, 35, label);
    if (duration) snprintf(label, sizeof label, "/%02u:%02u", duration / 60, duration % 60);
    else snprintf(label, sizeof label, "/--:--");
    textAt(53, 44, label);
    oled.drawRect(91, 43, 36, 6, SSD1306_WHITE);
    if (durationMs) oled.fillRect(92, 44, 34ULL * min(elapsedMs, durationMs) / durationMs, 4, SSD1306_WHITE);
    buttonSymbol(4, 55, '<', leftDown);
    textAt(20, 55, "PREV");
    buttonSymbol(118, 55, '>', rightDown);
    textAt(92, 55, "NEXT");
    const char* action = controls.play_label({playbackState(), activeTrack});
    textAt((128 - int(strlen(action) * 6)) / 2, 55, action);
    oled.display();
}

void handle(Button button) {
    auto action = controls.press(button, {playbackState(), activeTrack});
    switch (action) {
    case Action::show_track:
        notice = nullptr;
        break;
    case Action::play_selected: {
        const unsigned number = unsigned(controls.selection() + 1);
        const uint32_t durationMs = controls.selection() < knownTrackCount
            ? trackMetadata[controls.selection()].durationMs : 0;
        if (audioReady && playbackStart(number, durationMs)) {
            activeTrack = controls.selection();
            notice = nullptr;
        } else {
            notice = "MP3-TF error";
            Serial.printf("Could not start MP3 track %u.\n", number);
        }
        break;
    }
    case Action::pause: playbackPause(); break;
    case Action::resume: playbackResume(); break;
    case Action::apply_volume: playbackSetVolume(controls.output_volume()); break;
    default: break;
    }
    dirty = true;
}

void sideButton(Edge edge, bool left) {
    if (edge == Edge::none) return;
    const bool down = edge == Edge::down;
    if (left) {
        leftDown = down;
        handle(down ? Button::left_down : Button::left_release);
    } else {
        rightDown = down;
        handle(down ? Button::right_down : Button::right_release);
    }
}

void initOled() {
    Wire.begin(pins::oledSda, pins::oledScl);
    for (uint8_t address : {0x3c, 0x3d}) {
        Wire.beginTransmission(address);
        if (Wire.endTransmission() || !oled.begin(SSD1306_SWITCHCAPVCC, address, false, false)) continue;
        oledReady = true;
        oled.clearDisplay();
        oled.setTextColor(SSD1306_WHITE);
        oled.setTextWrap(false);
        textAt(0, 0, "Starting MP3-TF...");
        oled.display();
        return;
    }
    Serial.println("SSD1306 not found at 0x3C or 0x3D. Check 3V3, SDA21 and SCL22.");
}
} // namespace

void setup() {
    Serial.begin(115200);
    pinMode(pins::left, INPUT_PULLUP);
    pinMode(pins::middle, INPUT_PULLUP);
    pinMode(pins::right, INPUT_PULLUP);
    initOled();

    startupStatus("Starting MP3-TF...");
    audioReady = playbackBegin();
    if (audioReady) {
        startupStatus("Reading TF card...");
        trackCount = playbackTrackCount();
        if (!trackCount) notice = "No MP3 tracks";
    } else {
        notice = "MP3-TF not found";
    }
    controls = Controls(trackCount);
    if (audioReady) playbackSetVolume(controls.output_volume());
    Serial.printf("Ready: %u MP3 tracks. MP3-TF %s.\n", trackCount, audioReady ? "ready" : "failed");
    startupStatus("Ready");
    draw();
}

void loop() {
    if (!controls.has_selection()) { delay(20); return; }
    const auto before = playbackState();
    playbackService();
    if (before != playbackState()) dirty = true;
    if (playbackState() != Playback::idle) {
        const unsigned actualTrack = playbackCurrentTrackNumber();
        if (actualTrack && actualTrack <= trackCount && activeTrack != actualTrack - 1) {
            activeTrack = actualTrack - 1;
            dirty = true;
        }
    }
    static uint32_t lastSecond = UINT32_MAX;
    const uint32_t second = millis() / 1000;
    if (second != lastSecond) {
        lastSecond = second;
        if (playbackState() == Playback::playing) dirty = true;
    }
    const auto now = millis();
    sideButton(leftButton.poll(digitalRead(pins::left) == LOW, now), true);
    sideButton(rightButton.poll(digitalRead(pins::right) == LOW, now), false);
    const auto click = middleClicks.poll(middleButton.poll(digitalRead(pins::middle) == LOW, now), now);
    if (click == MiddleButton::Click::single) handle(Button::middle_click);
    if (click == MiddleButton::Click::twice) handle(Button::middle_double_click);
    if (dirty) draw();
    delay(1);
}
