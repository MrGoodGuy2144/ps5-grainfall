// Grainfall - turns the world into colours, with glow from hot things.
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "canvas.hpp"
#include "sim.hpp"

namespace grain
{
struct View
{
    std::uint32_t image[W * H];
    int glow[AH][AS][3];      // light, one value per air block
    int emit[AH][AS][3];
};
[[nodiscard]] Rgb item_colour(int item) noexcept; // elements and tools
void shade(View &v, const World &w) noexcept;     // world -> image
// image -> the top 960 rows of the screen, three pixels a cell, moved by (sx, sy).
void enlarge(const View &v, std::uint32_t *screen, int sx, int sy) noexcept;
} // namespace grain
