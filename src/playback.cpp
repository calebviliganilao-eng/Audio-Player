#include "playback.hpp"
#include "pins.hpp"

#include <Arduino.h>
#include <DFRobotDFPlayerMini.h>

namespace {
HardwareSerial mp3Serial(2);
DFRobotDFPlayerMini dfPlayer;
player::Playback state = player::Playback::idle;
bool online = false;
bool queryTrackPending = false;
unsigned currentTrackNumber = 0;
uint32_t queryTrackAt = 0;
uint32_t elapsedMs = 0, startedAt = 0, totalMs = 0;
}

bool playbackBegin() {
    mp3Serial.begin(9600, SERIAL_8N1, pins::mp3Rx, pins::mp3Tx);
    Serial.println("MP3-TF UART 9600 baud.");
    delay(1500);
    online = dfPlayer.begin(mp3Serial, true, true);
    if (!online) {
        Serial.println("MP3-TF not ready. Check UART wiring and insert its TF card.");
        return false;
    }
    return true;
}

unsigned playbackTrackCount() {
    if (!online) return 0;
    const int count = dfPlayer.readFileCounts(DFPLAYER_DEVICE_SD);
    if (count < 0) {
        const uint8_t type = dfPlayer.readType();
        const uint16_t value = dfPlayer.read();
        Serial.printf("MP3-TF track-count query failed: type=%u value=%u\n", type, value);
        return 0;
    }
    return static_cast<unsigned>(count);
}

unsigned playbackCurrentTrackNumber() { return currentTrackNumber; }

bool playbackStart(unsigned trackNumber, uint32_t durationMs) {
    if (!online || !trackNumber || trackNumber > 65535) return false;
    dfPlayer.play(static_cast<int>(trackNumber));
    currentTrackNumber = trackNumber;
    queryTrackPending = true;
    queryTrackAt = millis() + 500;
    elapsedMs = 0;
    startedAt = millis();
    totalMs = durationMs;
    state = player::Playback::playing;
    return true;
}

void playbackPause() {
    if (online && state == player::Playback::playing) {
        elapsedMs += millis() - startedAt;
        dfPlayer.pause();
        state = player::Playback::paused;
    }
}

void playbackResume() {
    if (online && state == player::Playback::paused) {
        dfPlayer.start();
        startedAt = millis();
        state = player::Playback::playing;
    }
}

void playbackService() {
    while (online && dfPlayer.available()) {
        const uint8_t type = dfPlayer.readType();
        const uint16_t value = dfPlayer.read();
        if (type == DFPlayerPlayFinished) {
            if (state == player::Playback::playing) elapsedMs += millis() - startedAt;
            if (totalMs) elapsedMs = totalMs;
            state = player::Playback::idle;
            startedAt = 0;
            queryTrackPending = false;
        }
        else if (type == DFPlayerError) Serial.printf("MP3-TF error: %u\n", value);
    }
    if (online && queryTrackPending && static_cast<int32_t>(millis() - queryTrackAt) >= 0) {
        queryTrackPending = false;
        const int reported = dfPlayer.readCurrentFileNumber(DFPLAYER_DEVICE_SD);
        if (reported > 0) {
            currentTrackNumber = static_cast<unsigned>(reported);
            Serial.printf("MP3-TF current file: %u\n", currentTrackNumber);
        } else {
            Serial.println("MP3-TF current-file query unavailable; using requested track number.");
        }
    }
}

void playbackSetVolume(unsigned percent) {
    if (percent > 100) percent = 100;
    if (online) dfPlayer.volume(static_cast<uint8_t>((percent * 30U + 50U) / 100U));
}

player::Playback playbackState() { return state; }

uint32_t playbackElapsedMilliseconds() {
    const uint32_t current = elapsedMs + (state == player::Playback::playing ? millis() - startedAt : 0);
    return totalMs && current > totalMs ? totalMs : current;
}
