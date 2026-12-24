// Grainfall - drawing helpers for the maps. Boxes leave out their right and bottom edge.
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "sim.hpp"

#include <initializer_list>

namespace grain::maps
{
struct Pen
{
    World &w;
    int r(int n) noexcept;                                    // random, 0..n-1
    [[nodiscard]] int type(int x, int y) const noexcept;      // Wall outside the world
    void dot(int x, int y, int t) noexcept { put(w, x, y, t); }
    void box(int x0, int y0, int x1, int y1, int t) noexcept { fill(w, x0, y0, x1, y1, t); }
    void pour(int x0, int y0, int x1, int y1, int t) noexcept; // like box, only into free space
    void frame(int x0, int y0, int x1, int y1, int thick, int t) noexcept;
    void tank(int x0, int y0, int x1, int y1, int thick, int t) noexcept; // open at the top
    void line(int x0, int y0, int x1, int y1, int radius, int t) noexcept;
    void disc(int cx, int cy, int rx, int ry, int t) noexcept;
    void ring(int cx, int cy, int radius, int thick, int t) noexcept;
    void roof(int cx, int y, int half, int h, int t) noexcept; // a triangle, tip up
    // Ground up to y = base with two waves of the given height; `skin` cells of t over stone.
    void hills(int base, int height, int t, int skin, int phase = 0) noexcept;
    void slope(int x0, int y0, int x1, int y1, int t) noexcept; // solid from the line down
    [[nodiscard]] int top(int x) const noexcept;               // first cell that isn't free or liquid
    [[nodiscard]] int soil(int x) const noexcept;              // the same, seeing through trees
    void spring(int x0, int y0, int x1, int y1, int t) noexcept; // cloners that give t
    void temper(int x0, int y0, int x1, int y1, int degrees) noexcept;
    void light(int x0, int y0, int x1, int y1) noexcept;       // sets what burns alight
    void tree(int x, int h) noexcept;
    void pine(int x, int h, bool snowy = false) noexcept;
    void palm(int x, int h, int lean) noexcept;
    void house(int x, int y, int wide, int h, int wall, int roofing) noexcept; // y: the floor
    void block(int x, int y, int wide, int floors, int wall) noexcept;         // flats, y: the ground
    void sow(int n, int x0, int x1) noexcept;                  // seeds on the ground
    void snowfall(int x0, int x1, int depth) noexcept;         // snow on whatever is there
};

void classic(World &w, int k) noexcept;
void nature(Pen &p, int k) noexcept;
void fires(Pen &p, int k) noexcept;
void cold(Pen &p, int k) noexcept;
void machines(Pen &p, int k) noexcept;
void waters(Pen &p, int k) noexcept;
void places(Pen &p, int k) noexcept;
void wrecking(Pen &p, int k) noexcept;
void bangs(Pen &p, int k) noexcept;
void power(Pen &p, int k) noexcept;
void challenges(Pen &p, int k) noexcept;
} // namespace grain::maps
