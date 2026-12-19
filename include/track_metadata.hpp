#pragma once

#include <cstddef>
#include <cstdint>

struct TrackMetadata { const char* title; uint32_t durationMs; };

constexpr TrackMetadata trackMetadata[] = {
    {"Uncle Dags - Bodybag", 141000},
    {"BUDOTS 1", 301000},
    {"Uncle Dags - Buenos Dias", 226000},
    {"PAPAP DOL", 266000},
};
constexpr size_t knownTrackCount = sizeof(trackMetadata) / sizeof(trackMetadata[0]);
