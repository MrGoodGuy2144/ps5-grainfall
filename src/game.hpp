// Grainfall - the game: controls, menus and the frame.
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstdint>

namespace grain
{
// The DualSense's own button bits.
enum Button : std::uint32_t
{
    b_l3 = 0x2, b_r3 = 0x4, b_options = 0x8, b_up = 0x10, b_right = 0x20, b_down = 0x40, b_left = 0x80,
    b_l2 = 0x100, b_r2 = 0x200, b_l1 = 0x400, b_r1 = 0x800, b_triangle = 0x1000, b_circle = 0x2000,
    b_cross = 0x4000, b_square = 0x8000, b_touch = 0x100000
};
struct Touch { bool down = false; int id = 0; float x = 0, y = 0; }; // 0..1 across the pad
struct Pad
{
    std::uint32_t held = 0;
    float lx = 0, ly = 0, rx = 0, ry = 0; // -1..1
    float l2 = 0, r2 = 0;                 // 0..1
    Touch touch[2];
    bool mouse = false; // PC only: the pointer sets the cursor
    float mouse_x = 0, mouse_y = 0;
};
struct Feedback { std::uint8_t rumble_low = 0, rumble_high = 0, r = 0, g = 0, b = 0; };

// All memory the game needs, zeroed; it is about 25 MB.
[[nodiscard]] unsigned long memory_size() noexcept;
void start(void *memory, const char *save_folder) noexcept;
// One frame: dt in seconds, 1920x1080 pixels out (0xAABBGGRR).
void frame(const Pad &pad, double dt, std::uint32_t *screen, Feedback &out) noexcept;
// Does the player want 120 frames a second? And what the screen really runs at.
[[nodiscard]] bool wants_120() noexcept;
void screen_rate(int hz) noexcept;
// The time the last frame took to make, shown with the frame rate.
void timing(float work_ms) noexcept;

// For the PC tests.
struct World;
[[nodiscard]] World &world() noexcept;
} // namespace grain
