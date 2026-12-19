#include "player_controls.hpp"

namespace player {

Action Controls::press(Button event, AudioStatus audio) {
    if (event == Button::left_down || event == Button::right_down) return Action::show_pressed;
    if (event == Button::middle_double_click) {
        mode_ = mode_ == Mode::playlist ? Mode::volume : Mode::playlist;
        return Action::show_focus;
    }

    if (mode_ == Mode::volume) {
        switch (event) {
        case Button::middle_click:
            muted_ = !muted_;
            break;
        case Button::left_release:
            if (volume_ > 0) volume_ -= 10;
            break;
        case Button::right_release:
            if (volume_ < 100) volume_ += 10;
            break;
        default: return Action::none;
        }
        return Action::apply_volume;
    }

    if (!has_selection()) return Action::none;
    switch (event) {
    case Button::left_release:
        selected_ = selected_ == 0 ? track_count_ - 1 : selected_ - 1;
        return Action::show_track;
    case Button::right_release:
        selected_ = (selected_ + 1) % track_count_;
        return Action::show_track;
    case Button::middle_click:
        if (audio.track == selected_) {
            if (audio.state == Playback::playing) return Action::pause;
            if (audio.state == Playback::paused) return Action::resume;
        }
        return Action::play_selected;
    default:
        return Action::none;
    }
}

const char* Controls::play_label(AudioStatus audio) const {
    return has_selection() && audio.state == Playback::playing && audio.track == selected_
        ? "Pause" : "Play";
}

} // namespace player
