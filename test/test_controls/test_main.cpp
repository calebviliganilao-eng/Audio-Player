#include "player_controls.hpp"
#include "buttons.hpp"

#include <unity.h>
#include <cstdio>
#include <cstring>

using namespace player;

void test_controls() {
    Debounce debounce;
    TEST_ASSERT_TRUE(debounce.poll(true, 10) == Edge::none);
    TEST_ASSERT_TRUE(debounce.poll(false, 14) == Edge::none);
    TEST_ASSERT_TRUE(debounce.poll(true, 18) == Edge::none);
    TEST_ASSERT_TRUE(debounce.poll(true, 40) == Edge::down);
    TEST_ASSERT_TRUE(debounce.poll(true, 80) == Edge::none);
    TEST_ASSERT_TRUE(debounce.poll(false, 90) == Edge::none);
    TEST_ASSERT_TRUE(debounce.poll(false, 112) == Edge::up);
    using Click = MiddleButton::Click;
    MiddleButton middle;
    TEST_ASSERT_TRUE(middle.poll(Edge::up, 100) == Click::none);
    TEST_ASSERT_TRUE(middle.poll(Edge::none, 421) == Click::single);
    TEST_ASSERT_TRUE(middle.poll(Edge::none, 422) == Click::none);
    TEST_ASSERT_TRUE(middle.poll(Edge::up, 500) == Click::none);
    TEST_ASSERT_TRUE(middle.poll(Edge::down, 650) == Click::none);
    TEST_ASSERT_TRUE(middle.poll(Edge::none, 900) == Click::none);
    TEST_ASSERT_TRUE(middle.poll(Edge::up, 920) == Click::twice);
    TEST_ASSERT_TRUE(middle.poll(Edge::none, 1300) == Click::none);
    TEST_ASSERT_TRUE(middle.poll(Edge::up, UINT32_MAX - 100) == Click::none);
    TEST_ASSERT_TRUE(middle.poll(Edge::none, 225) == Click::single);

    const AudioStatus idle{Playback::idle, 0};
    const AudioStatus playing{Playback::playing, 0};
    const AudioStatus paused{Playback::paused, 0};
    Controls controls(4); // Four records in the chapter's playlist.
    TEST_ASSERT_TRUE(controls.mode() == Mode::playlist && controls.selection() == 0);
    TEST_ASSERT_TRUE(controls.has_selection() && controls.output_volume() == 50);
    TEST_ASSERT_TRUE(controls.press(Button::middle_click, idle) == Action::play_selected);
    TEST_ASSERT_TRUE(controls.press(Button::middle_click, playing) == Action::pause);
    TEST_ASSERT_TRUE(controls.press(Button::middle_click, paused) == Action::resume);
    TEST_ASSERT_TRUE(std::strcmp(controls.play_label(playing), "Pause") == 0);
    TEST_ASSERT_TRUE(std::strcmp(controls.play_label(paused), "Play") == 0);
    TEST_ASSERT_TRUE(std::strcmp(controls.play_label(idle), "Play") == 0); // End of file.

    TEST_ASSERT_TRUE(controls.press(Button::left_down, playing) == Action::show_pressed);
    TEST_ASSERT_TRUE(controls.selection() == 0);
    TEST_ASSERT_TRUE(controls.press(Button::left_release, playing) == Action::show_track);
    TEST_ASSERT_TRUE(controls.selection() == 3);
    TEST_ASSERT_TRUE(std::strcmp(controls.play_label(playing), "Play") == 0);
    TEST_ASSERT_TRUE(controls.press(Button::middle_click, playing) == Action::play_selected);
    TEST_ASSERT_TRUE(controls.press(Button::middle_click, paused) == Action::play_selected);
    TEST_ASSERT_TRUE(controls.press(Button::right_release, idle) == Action::show_track);
    TEST_ASSERT_TRUE(controls.selection() == 0);

    TEST_ASSERT_TRUE(controls.press(Button::middle_double_click, playing) == Action::show_focus);
    TEST_ASSERT_TRUE(controls.mode() == Mode::volume);
    TEST_ASSERT_TRUE(controls.press(Button::right_down, playing) == Action::show_pressed);
    TEST_ASSERT_TRUE(controls.output_volume() == 50);
    TEST_ASSERT_TRUE(controls.press(Button::right_release, playing) == Action::apply_volume);
    TEST_ASSERT_TRUE(controls.output_volume() == 60);
    TEST_ASSERT_TRUE(controls.press(Button::middle_click, playing) == Action::apply_volume);
    TEST_ASSERT_TRUE(controls.muted() && controls.output_volume() == 0);
    controls.press(Button::left_release, playing);
    TEST_ASSERT_TRUE(controls.muted() && controls.output_volume() == 0);
    controls.press(Button::middle_click, playing);
    TEST_ASSERT_TRUE(!controls.muted() && controls.output_volume() == 50);
    for (int i = 0; i < 12; ++i) controls.press(Button::right_release, idle);
    TEST_ASSERT_TRUE(controls.output_volume() == 100);
    for (int i = 0; i < 12; ++i) controls.press(Button::left_release, idle);
    TEST_ASSERT_TRUE(controls.output_volume() == 0);
    controls.press(Button::middle_double_click, idle);
    TEST_ASSERT_TRUE(controls.mode() == Mode::playlist && controls.selection() == 0);

    Controls empty(0);
    TEST_ASSERT_TRUE(!empty.has_selection());
    TEST_ASSERT_TRUE(empty.press(Button::left_release, idle) == Action::none);
    TEST_ASSERT_TRUE(empty.press(Button::right_release, idle) == Action::none);
    TEST_ASSERT_TRUE(empty.press(Button::middle_click, idle) == Action::none);
    Controls single(1);
    single.press(Button::right_release, idle);
    single.press(Button::left_release, idle);
    TEST_ASSERT_TRUE(single.has_selection() && single.selection() == 0);
    Controls three(3);
    three.press(Button::left_release, idle);
    TEST_ASSERT_TRUE(three.selection() == 2);
 
}

int main() { 
    UNITY_BEGIN();
    RUN_TEST(test_controls);
    return UNITY_END();
}
