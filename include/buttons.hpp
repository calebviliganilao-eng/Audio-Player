#pragma once

#include <cstdint>

enum class Edge { none, down, up };

class Debounce {
public:
    Edge poll(bool down, std::uint32_t now) {
        if (down != raw_) {
            raw_ = down;
            changed_ = now;
        }
        if (down == stable_ || now - changed_ < 22) return Edge::none;
        stable_ = down;
        return down ? Edge::down : Edge::up;
    }

private:
    bool raw_ = false, stable_ = false;
    std::uint32_t changed_ = 0;
};

class MiddleButton {
public:
    enum class Click { none, single, twice };

    Click poll(Edge edge, std::uint32_t now) {
        if (waiting_ && !second_down_ && now - released_ > 320) {
            waiting_ = false;
            return Click::single;
        }
        if (edge == Edge::down && waiting_) second_down_ = true;
        if (edge != Edge::up) return Click::none;
        if (second_down_) {
            waiting_ = second_down_ = false;
            return Click::twice;
        }
        waiting_ = true;
        released_ = now;
        return Click::none;
    }

private:
    bool waiting_ = false, second_down_ = false;
    std::uint32_t released_ = 0;
};
