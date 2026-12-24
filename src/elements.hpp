// Grainfall - the element table.
// SPDX-License-Identifier: GPL-3.0-or-later
// No pointers in here: pointer tables land in .data.rel.ro, which the PS5 build tool lays out
// so that the loader refuses the program (tools/check-segments.py guards it).
#pragma once
#include <cstdint>

namespace grain
{
enum Type : std::uint8_t
{
    Empty, Wall,
    Sand, Gravel, Dirt, Mud, Salt, Snow, Ash,
    Water, SaltWater, Oil, Acid, Lava, LiquidN2,
    Stone, Wood, Metal, Glass, Ice,
    Fire, Steam, Smoke, Methane,
    Gunpowder, C4, Nitro, Fuse, Thermite, Firework, Coal,
    Seed, Plant, Flower,
    Battery, Cloner, Void,
    MoltenGlass, MoltenMetal, Scrap,
    TypeCount,
    // Tools: they act on the world instead of placing something.
    ToolHeat = 100, ToolCool, ToolLightning, ToolErase
};
enum class Kind : std::uint8_t { None, Solid, Powder, Liquid, Gas };

struct Element
{
    char name[14];
    std::uint8_t r, g, b;
    Kind kind;
    std::int16_t density;
    std::uint8_t conduct; // heat passed on, 0..255
    std::uint8_t flame;   // chance of catching fire from a flame, of 256
    std::uint8_t spread;  // liquids: cells moved sideways in a step
    std::uint8_t wind;    // how much moving air carries it
    std::int16_t start;   // degrees C when placed
    char about[64];
};

inline constexpr Element elements[TypeCount] = {
    {"Eraser", 0, 0, 0, Kind::None, 0, 0, 0, 0, 0, 22, "Clears whatever is there."},
    {"Wall", 92, 98, 116, Kind::Solid, 9999, 0, 0, 0, 0, 22, "Nothing gets through and nothing breaks it."},
    {"Sand", 226, 190, 112, Kind::Powder, 160, 40, 0, 0, 26, 22, "Piles up. Turns to glass when extremely hot."},
    {"Gravel", 134, 130, 128, Kind::Powder, 230, 50, 0, 0, 12, 22, "Heavy rubble, left when stone is blown up."},
    {"Dirt", 118, 80, 50, Kind::Powder, 150, 30, 0, 0, 20, 22, "Seeds sprout on it. Water makes it mud."},
    {"Mud", 78, 52, 34, Kind::Powder, 170, 50, 0, 0, 6, 22, "Wet dirt. Seeds love it."},
    {"Salt", 238, 236, 244, Kind::Powder, 140, 40, 0, 0, 30, 22, "Dissolves in water and melts ice."},
    {"Snow", 226, 240, 255, Kind::Powder, 60, 30, 0, 0, 50, -12, "Light and cold. Melts to water."},
    {"Ash", 108, 104, 104, Kind::Powder, 50, 20, 0, 0, 70, 60, "What a fire leaves behind."},
    {"Water", 44, 118, 226, Kind::Liquid, 100, 90, 0, 7, 14, 22, "Flows, boils, freezes, puts out fire."},
    {"Salt water", 74, 142, 214, Kind::Liquid, 108, 90, 0, 7, 14, 22, "Heavier than water. Boils to steam and salt."},
    {"Oil", 92, 66, 40, Kind::Liquid, 80, 30, 60, 5, 14, 22, "Floats on water and burns for a long time."},
    {"Acid", 158, 240, 50, Kind::Liquid, 104, 60, 0, 6, 14, 22, "Eats nearly everything except glass and wall."},
    {"Lava", 255, 92, 20, Kind::Liquid, 260, 60, 0, 2, 0, 1500, "Sets things on fire. Cools to stone."},
    {"Liquid N2", 170, 226, 255, Kind::Liquid, 81, 120, 0, 8, 16, -200, "Bitterly cold. Freezes what it touches."},
    {"Stone", 112, 114, 122, Kind::Solid, 9999, 40, 0, 0, 0, 22, "Melts to lava. Explosions turn it to gravel."},
    {"Wood", 140, 92, 50, Kind::Solid, 9999, 14, 10, 0, 0, 22, "Burns slowly and leaves ash."},
    {"Metal", 156, 166, 182, Kind::Solid, 9999, 240, 0, 0, 0, 22, "Carries heat and electricity. Melts if hot enough."},
    {"Glass", 164, 208, 216, Kind::Solid, 9999, 60, 0, 0, 0, 22, "Acid proof, but explosions shatter it."},
    {"Ice", 150, 206, 246, Kind::Solid, 9999, 80, 0, 0, 0, -20, "Frozen water. Melts when warm."},
    {"Fire", 255, 150, 40, Kind::Gas, -20, 60, 0, 0, 90, 900, "Burns what it touches and rises."},
    {"Steam", 190, 206, 224, Kind::Gas, -12, 50, 0, 0, 90, 120, "Rises and fades away, or cools and falls as rain."},
    {"Smoke", 82, 82, 90, Kind::Gas, -8, 10, 0, 0, 100, 150, "Drifts away."},
    {"Methane", 120, 150, 110, Kind::Gas, -4, 10, 255, 0, 100, 22, "Burns in a flash. Keep it bottled up."},
    {"Gunpowder", 72, 72, 82, Kind::Powder, 145, 10, 255, 0, 26, 22, "Burns in a flash. A big heap goes bang."},
    {"C4", 206, 200, 150, Kind::Solid, 9999, 10, 200, 0, 0, 22, "Plastic explosive. Light it or shock it."},
    {"Nitro", 60, 196, 120, Kind::Liquid, 120, 20, 255, 6, 10, 22, "Liquid explosive. Even stronger than C4."},
    {"Fuse", 176, 128, 96, Kind::Solid, 9999, 4, 255, 0, 0, 22, "Burns along its length. Draw a line of it."},
    {"Thermite", 166, 96, 78, Kind::Powder, 200, 60, 50, 0, 8, 22, "Burns hot enough to melt metal."},
    {"Firework", 224, 70, 110, Kind::Powder, 150, 10, 255, 0, 10, 22, "Light it and look up."},
    {"Coal", 42, 42, 48, Kind::Powder, 155, 20, 14, 0, 12, 22, "Hard to light, glows for ages."},
    {"Seed", 200, 176, 90, Kind::Powder, 110, 10, 60, 0, 30, 22, "Drop it on dirt or mud to grow a flower."},
    {"Plant", 58, 158, 62, Kind::Solid, 9999, 10, 70, 0, 0, 22, "Drinks water to spread. Burns fast."},
    {"Flower", 244, 120, 170, Kind::Solid, 9999, 10, 90, 0, 0, 22, "Petals."},
    {"Battery", 86, 176, 96, Kind::Solid, 9999, 10, 0, 0, 0, 22, "Sends sparks into metal it touches."},
    {"Cloner", 226, 190, 40, Kind::Solid, 9999, 0, 0, 0, 0, 22, "Copies the first thing that touches it, forever."},
    {"Void", 58, 22, 80, Kind::Solid, 9999, 0, 0, 0, 0, 22, "Swallows anything loose that touches it."},
    {"Molten glass", 255, 170, 90, Kind::Liquid, 240, 60, 0, 1, 0, 1800, ""},
    {"Molten metal", 255, 190, 110, Kind::Liquid, 300, 200, 0, 3, 0, 1800, ""},
    {"Scrap", 140, 148, 162, Kind::Powder, 240, 200, 0, 0, 8, 22, ""},
};

inline constexpr int category_count = 6;
inline constexpr char category_names[category_count][12] = {"Powders", "Liquids", "Solids",
                                                            "Fire & gas", "Boom", "Special"};
inline constexpr int category_max = 9;
// Empty-terminated.
inline constexpr std::uint8_t categories[category_count][category_max + 1] = {
    {Sand, Gravel, Dirt, Salt, Snow, Coal, Ash, Seed},
    {Water, SaltWater, Oil, Acid, Lava, LiquidN2, Mud},
    {Wall, Stone, Wood, Metal, Glass, Ice, Plant},
    {Fire, Methane, Steam, Smoke, ToolHeat, ToolCool},
    {Gunpowder, C4, Nitro, Fuse, Thermite, Firework},
    {ToolErase, ToolLightning, Battery, Cloner, Void},
};
struct Tool
{
    char name[14];
    std::uint8_t r, g, b;
    char about[64];
};
inline constexpr Tool tools[4] = {
    {"Heat", 255, 80, 50, "Warms up whatever is under the brush."},
    {"Cool", 90, 180, 255, "Cools down whatever is under the brush."},
    {"Lightning", 220, 220, 255, "Strikes the ground below the cursor."},
    {"Eraser", 200, 200, 210, "Clears whatever is there. L2 always erases too."},
};
} // namespace grain
