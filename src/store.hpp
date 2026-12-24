// Grainfall - worlds and settings on disk.
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "sim.hpp"

namespace grain::store
{
constexpr int slots = 6;      // slot number `slots` is the automatic one
constexpr int thumb_w = W / 4, thumb_h = H / 4;
using Thumb = std::uint32_t[thumb_w * thumb_h];

void folder(const char *path) noexcept; // where files go; call once, first
bool save(int slot, const World &w, const std::uint32_t *image) noexcept;
bool load(int slot, World &w) noexcept; // the world is untouched if this fails
bool thumb(int slot, Thumb &t) noexcept;
struct Settings
{
    int volume = 7, rumble = 1, touch_draws = 1, show_fps = 0, fast = 1;
};
void write(const Settings &s) noexcept;
void read(Settings &s) noexcept;
} // namespace grain::store
