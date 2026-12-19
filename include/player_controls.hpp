#pragma once

#include <cstddef>

namespace player {

enum class Button { left_down, left_release, right_down, right_release, middle_click, middle_double_click };
enum class Mode { playlist, volume };
enum class Playback { idle, playing, paused };
enum class Action { none, show_pressed, show_focus, show_track, play_selected, pause, resume, apply_volume };

// Supply the decoder's last confirmed state. The track number is ignored when idle.
struct AudioStatus {
    Playback state;
    std::size_t track;
};

class Controls {
public:
    explicit Controls(std::size_t track_count) : track_count_(track_count) {}

    Action press(Button event, AudioStatus audio);
    const char* play_label(AudioStatus audio) const;
    Mode mode() const { return mode_; }
    bool has_selection() const { return track_count_ != 0; }
    std::size_t selection() const { return selected_; } // Valid when has_selection() is true.
    bool muted() const { return muted_; }
    unsigned output_volume() const { return muted_ ? 0 : volume_; }

private:
    std::size_t track_count_;
    std::size_t selected_ = 0;
    Mode mode_ = Mode::playlist;
    unsigned volume_ = 50;
    bool muted_ = false;
};

} // namespace player
