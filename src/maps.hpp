// Grainfall - the built-in maps, by category.
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "sim.hpp"

namespace grain::maps
{
struct Info
{
    char name[20];
    char about[84];
};
enum Group { Nature, Fires, Cold, Machines, Waters, Places, Wrecking, Bangs, Power, Challenges, group_count };
inline constexpr char group_names[group_count][16] = {"Nature", "Fire & lava", "Ice & snow", "Machines", "Water",
                                                      "Places", "Demolition", "Explosives", "Electricity", "Challenges"};
constexpr int group_max = 12;
[[nodiscard]] const Info &info(int group, int k) noexcept;
[[nodiscard]] int count(int group) noexcept;
[[nodiscard]] int total() noexcept;
void load(World &w, int group, int k) noexcept; // replaces the whole world
} // namespace grain::maps
