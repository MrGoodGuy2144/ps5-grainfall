// Grainfall - the falling sand world. No console or PC calls in here.
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "elements.hpp"

namespace grain
{
constexpr int W = 640, H = 320;      // cells
constexpr int S = W + 2;             // stride: one wall cell all round, so no edge checks
constexpr int cell_total = S * (H + 2);
constexpr int AB = 4;                // cells per air block
constexpr int AS = W / AB + 2, AH = H / AB + 2;
constexpr int air_total = AS * AH;
constexpr int ambient = 22;

struct Cell
{
    std::uint8_t type;
    std::uint8_t shade; // random, fixed per grain: colour variation
    std::uint8_t tick;  // step it was last moved in
    std::uint8_t vel;   // falling speed, 1/8 cells a step
    std::int16_t life;  // burning/spark/fuse time, plant growth, what a cloner copies
    std::int16_t temp;  // degrees C
};
static_assert(sizeof(Cell) == 8);

// Something thrown through the air: debris, rockets, sparks.
struct Flyer
{
    enum What : std::uint8_t { Debris, Rocket, Spark };
    float x, y, vx, vy;
    Cell cell;
    std::int16_t life;
    What what;
    std::uint8_t r, g, b;
};
constexpr int flyer_max = 12000;

struct Bolt
{
    static constexpr int points = 48;
    float x[points], y[points];
    int count, life;
};

// What happened in the last step, for sound, rumble and screen shake.
struct Events
{
    float boom;     // strength of the largest explosion, 0..1
    float boom_x;   // -1..1
    int booms, pops, zaps;
    int powder, liquid, fire; // grains that moved / burned
};

struct World
{
    Cell cells[cell_total];
    float pressure[air_total], vx[air_total], vy[air_total];
    float blast[(W / 8) * (H / 8)];
    std::uint8_t solid[air_total];
    Flyer flyers[flyer_max];
    int flyer_count;
    Bolt bolt;
    Events events;
    std::uint32_t tick;
    std::uint32_t seed;
    int hurt_x0, hurt_y0, hurt_x1, hurt_y1, hurt_in; // where explosions were, steps until collapse()
    int grains; // cells in use, counted each step
};

[[nodiscard]] constexpr int at(int x, int y) noexcept { return (y + 1) * S + x + 1; }
[[nodiscard]] constexpr bool inside(int x, int y) noexcept
{
    return x >= 0 && y >= 0 && x < W && y < H;
}

void clear(World &w) noexcept;
void step(World &w) noexcept;
void put(World &w, int x, int y, int type) noexcept; // one cell, whatever was there
// A brush stamp. density 0..1 thins out loose material; solids always fill.
void paint(World &w, int x, int y, int radius, int type, float density, bool square) noexcept;
void blow(World &w, float x, float y, int radius, float vx, float vy) noexcept;
void lightning(World &w, int x, int y) noexcept;
void explode(World &w, int x, int y, float energy) noexcept;
void fill(World &w, int x0, int y0, int x1, int y1, int type) noexcept;

constexpr int scene_count = 6;
inline constexpr char scene_names[scene_count][16] = {"Garden", "Volcano", "Hourglass",
                                                      "Demolition", "Fireworks", "Power plant"};
void load_scene(World &w, int scene) noexcept;
// Makes a world read from a file safe to run.
void sanitise(World &w) noexcept;
} // namespace grain
