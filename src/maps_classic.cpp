// Grainfall - the six maps of version 1.0.
// SPDX-License-Identifier: GPL-3.0-or-later
#include "maps_pen.hpp"

#include <cmath>
#include <cstdlib>

namespace grain::maps
{
namespace
{
inline std::uint32_t rnd(World &w) noexcept
{
    std::uint32_t s = w.seed;
    s ^= s << 13;
    s ^= s >> 17;
    s ^= s << 5;
    return w.seed = s;
}
inline bool odds(World &w, unsigned n) noexcept { return (rnd(w) >> 16) < n; }
void line(World &w, int x0, int y0, int x1, int y1, int r, int type) noexcept
{
    const int ax = std::abs(x1 - x0), ay = std::abs(y1 - y0), n = (ax > ay ? ax : ay) + 1;
    for (int k = 0; k <= n; ++k)
        for (int dy = -r; dy <= r; ++dy)
            for (int dx = -r; dx <= r; ++dx)
                if (dx * dx + dy * dy <= r * r + r)
                    put(w, x0 + (x1 - x0) * k / n + dx, y0 + (y1 - y0) * k / n + dy, type);
}
// Rolling ground: height of the surface at x.
int hill(int x, float base, float a, float b) noexcept
{
    const float f = static_cast<float>(x);
    return static_cast<int>(base + std::sin(f * a) * 12.0F + std::sin(f * b + 1.7F) * 7.0F);
}

void garden(World &w) noexcept
{
    for (int x = 0; x < W; ++x)
    {
        // A pond right of the middle.
        const float d = (static_cast<float>(x) - 420.0F) / 82.0F;
        const int dip = d > -1.0F && d < 1.0F ? static_cast<int>(40.0F * (1.0F - d * d)) : 0;
        const int top = hill(x, 236.0F, 0.013F, 0.031F) + dip;
        for (int y = top; y < H; ++y)
            put(w, x, y, y > top + 34 + static_cast<int>(rnd(w) % 4U) ? Stone : dip > 0 && y < top + 5 ? Sand : Dirt);
        for (int y = 246; y < top; ++y) put(w, x, y, dip > 0 ? Water : Empty);
    }
    for (int k = 0; k < 60; ++k)
    {
        const int x = 10 + static_cast<int>(rnd(w) % 310U);
        put(w, x, hill(x, 236.0F, 0.013F, 0.031F) - 2, Seed);
    }
    for (int k = 0; k < 24; ++k)
    {
        const int x = 520 + static_cast<int>(rnd(w) % 110U);
        put(w, x, hill(x, 236.0F, 0.013F, 0.031F) - 2, Seed);
    }
    // A rocky ledge on the right with a spring that feeds the pond.
    line(w, 639, 128, 566, 134, 7, Stone);
    line(w, 639, 118, 600, 118, 3, Stone);
    line(w, 612, 112, 622, 112, 1, Cloner);
    for (int x = 606; x < 630; ++x) for (int y = 108; y < 116; ++y)
        if (w.cells[at(x, y)].type == Cloner) w.cells[at(x, y)].life = Water;
    // A tree.
    line(w, 120, 252, 122, 176, 4, Wood);
    line(w, 122, 200, 92, 168, 2, Wood);
    line(w, 122, 192, 156, 160, 2, Wood);
    constexpr int leaf[6][3] = {{90, 160, 20}, {122, 146, 26}, {156, 154, 21}, {106, 134, 17}, {142, 134, 18}, {124, 166, 18}};
    for (const auto &l : leaf)
        for (int dy = -l[2]; dy <= l[2]; ++dy)
            for (int dx = -l[2]; dx <= l[2]; ++dx)
                if (dx * dx + dy * dy < l[2] * l[2] && w.cells[at(l[0] + dx, l[1] + dy)].type == Empty && !odds(w, 9000))
                    put(w, l[0] + dx, l[1] + dy, Plant);
}

void volcano(World &w) noexcept
{
    for (int x = 0; x < W; ++x)
    {
        const float d = std::fabs(static_cast<float>(x) - 320.0F);
        int top = 286;
        if (d < 190.0F) top = static_cast<int>(286.0F - 176.0F * std::pow(1.0F - d / 190.0F, 1.35F));
        if (top < 146) top = 146;
        for (int y = top; y < H; ++y) put(w, x, y, Stone);
        for (int y = 262; y < top; ++y) put(w, x, y, Water);
    }
    // The chamber and the vent.
    for (int y = 200; y < 292; ++y)
        for (int x = 240; x < 400; ++x)
        {
            const float u = (static_cast<float>(x) - 320.0F) / 70.0F, v = (static_cast<float>(y) - 250.0F) / 34.0F;
            if (u * u + v * v < 1.0F) put(w, x, y, Lava);
        }
    fill(w, 311, 140, 329, 230, Lava);
    // Fed from just inside the crater, so it fills up and runs down both sides.
    for (int x = 314; x < 326; ++x)
    {
        put(w, x, 142, Cloner);
        w.cells[at(x, 142)].life = Lava;
    }
    // Woods on the slopes.
    for (int x = 150; x < 500; x += 17)
    {
        if (x > 262 && x < 378) continue;
        int y = 100;
        while (y < H && w.cells[at(x, y)].type == Empty) ++y;
        if (y > 260) continue;
        line(w, x, y, x, y - 12, 1, Wood);
        for (int k = 0; k < 12; ++k) fill(w, x - k / 2, y - 24 + k, x + k / 2 + 1, y - 23 + k, Plant);
    }
}

void hourglass(World &w) noexcept
{
    for (int y = 24; y < 300; ++y)
    {
        const float t = std::fabs(static_cast<float>(y) - 162.0F) / 138.0F;
        const int half = 3 + static_cast<int>(116.0F * std::pow(t, 0.75F));
        for (int k = 0; k < 5; ++k)
        {
            put(w, 320 - half - k, y, Glass);
            put(w, 320 + half + k, y, Glass);
        }
        if (y > 58 && y < 154)
            for (int x = 320 - half + 1; x < 320 + half; ++x) put(w, x, y, (y / 14) % 3 == 0 ? Salt : Sand);
    }
    fill(w, 190, 14, 450, 26, Wood);
    fill(w, 190, 298, 450, 312, Wood);
    fill(w, 194, 26, 200, 298, Wood);
    fill(w, 440, 26, 446, 298, Wood);
}

void demolition(World &w) noexcept
{
    fill(w, 0, 292, W, H, Stone);
    fill(w, 0, 286, W, 292, Dirt);
    constexpr int tower[4][3] = {{70, 96, 130}, {200, 130, 60}, {372, 110, 104}, {516, 86, 160}};
    for (const auto &t : tower)
    {
        const int x0 = t[0], x1 = t[0] + t[1];
        for (int y = 286; y > t[2] + 24; y -= 28)
        {
            fill(w, x0, y - 28, x1, y - 24, Stone);
            fill(w, x0, y - 24, x0 + 5, y, Stone);
            fill(w, x1 - 5, y - 24, x1, y, Stone);
            for (int x = x0 + 26; x < x1 - 16; x += 26) fill(w, x, y - 24, x + 3, y, Metal);
            fill(w, x0, y - 17, x0 + 3, y - 8, Glass);
            fill(w, x1 - 3, y - 17, x1, y - 8, Glass);
            if ((rnd(w) >> 31) != 0) fill(w, x0 + 9, y - 5, x0 + 20, y, Wood);
        }
        for (int x = x0 + 8; x < x1 - 12; x += 26) fill(w, x, 274, x + 14, 286, C4);
    }
    // One fuse joins every charge; its free end is on the left.
    // It runs deep in the rock, where the blasts don't cut it.
    fill(w, 12, 316, 600, 318, Fuse);
    fill(w, 12, 276, 15, 318, Fuse);
    for (const auto &t : tower)
    {
        for (int x = t[0] + 14; x < t[0] + t[1] - 6; x += 26) fill(w, x, 286, x + 2, 316, Fuse);
    }
}

void fireworks(World &w) noexcept
{
    fill(w, 0, 300, W, H, Stone);
    fill(w, 0, 296, W, 300, Dirt);
    for (int k = 0; k < 7; ++k)
    {
        const int x = 64 + k * 82;
        fill(w, x, 262, x + 3, 293, Metal);
        fill(w, x + 17, 262, x + 20, 293, Metal);
        fill(w, x + 3, 282 - (k % 3) * 4, x + 17, 293, Firework);
    }
    fill(w, 20, 293, 600, 296, Fuse);
    for (int k = 0; k < 7; ++k) fill(w, 67 + k * 82, 293, 81 + k * 82, 295, Fuse);
    fill(w, 20, 270, 22, 294, Fuse);
}

void power_plant(World &w) noexcept
{
    fill(w, 0, 300, W, H, Stone);
    // A coal furnace under a boiler, and a condenser roof.
    fill(w, 90, 262, 250, 300, Stone);
    fill(w, 98, 268, 242, 300, Empty);
    fill(w, 98, 284, 242, 300, Coal);
    fill(w, 94, 262, 246, 268, Metal);
    fill(w, 90, 150, 96, 262, Metal);
    fill(w, 244, 150, 250, 262, Metal);
    fill(w, 96, 196, 244, 262, Water);
    line(w, 40, 92, 330, 66, 4, Metal);
    line(w, 330, 66, 420, 120, 4, Metal);
    line(w, 40, 92, 40, 130, 4, Metal);
    fill(w, 60, 268, 98, 274, Empty);
    fill(w, 242, 268, 280, 274, Empty);
    for (int x = 98; x < 242; ++x)
    {
        put(w, x, 283, Fire);
        for (int y = 284; y < 288; ++y) w.cells[at(x, y)].life = static_cast<std::int16_t>(900 + rnd(w) % 900U);
    }
    // A battery, a long wire and what it sets off.
    fill(w, 330, 286, 344, 300, Battery);
    fill(w, 344, 290, 470, 293, Metal);
    fill(w, 468, 230, 471, 293, Metal);
    fill(w, 468, 228, 560, 231, Metal);
    fill(w, 556, 231, 560, 262, Metal);
    fill(w, 536, 296, 582, 300, Wood);
    fill(w, 540, 262, 578, 296, Wood);
    fill(w, 546, 270, 572, 290, Gunpowder);
    fill(w, 556, 262, 560, 270, Fuse);
    fill(w, 440, 288, 446, 294, Empty); // the gap: bridge it with metal
}
} // namespace

void classic(World &w, int k) noexcept
{
    switch (k)
    {
    case 0: garden(w); break;
    case 1: volcano(w); break;
    case 2: hourglass(w); break;
    case 3: demolition(w); break;
    case 4: fireworks(w); break;
    default: power_plant(w); break;
    }
}
} // namespace grain::maps
