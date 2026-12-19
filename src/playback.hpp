#pragma once

#include <cstdint>
#include "player_controls.hpp"

bool playbackBegin();
unsigned playbackTrackCount();
unsigned playbackCurrentTrackNumber();
bool playbackStart(unsigned trackNumber, uint32_t durationMs);
void playbackPause();
void playbackResume();
void playbackService();
void playbackSetVolume(unsigned percent);
player::Playback playbackState();
uint32_t playbackElapsedMilliseconds();
