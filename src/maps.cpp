// Grainfall - the list of maps, and the helpers they are drawn with.
// SPDX-License-Identifier: GPL-3.0-or-later
#include "maps.hpp"
#include "maps_pen.hpp"

#include <cmath>
#include <cstdlib>

namespace grain::maps
{
namespace
{
constexpr Info list[group_count][group_max] = {
    {{"Garden", "A spring, a pond and flowers about to grow."},
     {"Waterfall", "A river runs over the cliff and never stops."},
     {"Forest", "Hills full of trees. Mind the matches."},
     {"Oasis", "Palms round a pool in the dunes."},
     {"Mountain lake", "Snowy peaks on both sides of still water."},
     {"Beach", "Sand, salt water and a sandcastle that won't last."},
     {"Canyon", "A river far below a natural bridge."},
     {"Flower meadow", "Seeds and a light rain. Give it a minute."},
     {"Floating islands", "Gardens in the sky, one with its own waterfall."},
     {"Dripping cave", "Pools and stalactites, one drop at a time."},
     {"Swamp", "Mud, dead trees and gas seeping out. No open flames!"}},
    {{"Volcano", "A lake of fire in the rock, open at the top."},
     {"Twin volcanoes", "Two craters, one village in between."},
     {"Lava lake", "A fortress over molten rock, on one thin bridge."},
     {"Campfire", "Tents, logs and a fire that never goes out."},
     {"Lava falls", "Molten rock pours from ledge to ledge."},
     {"Forest fire", "It has just started on the left. Can you stop it?"},
     {"Oil field", "Derricks, pockets of oil and one gusher."},
     {"House on fire", "A street of wooden houses; the first one is burning."},
     {"Burning mine", "Coal seams deep in the rock, glowing at one end."},
     {"Lava meets sea", "New land forms where the lava hits the water."},
     {"Meteor strike", "Look up. Then look at the village."}},
    {{"Snowy village", "Deep snow on every roof."},
     {"Igloo camp", "Ice domes, with a warm fire in the middle."},
     {"Iceberg", "Most of it is under water. The ship is close."},
     {"Frozen lake", "Thin ice over cold water. Heat makes a hole."},
     {"Glacier", "A river of ice between two mountains."},
     {"Ice palace", "Towers of ice. Lava would be rude."},
     {"Snowmen", "Three of them, with coal buttons."},
     {"Avalanche", "Only an ice wall holds the snow. Melt it."},
     {"Ice cave", "Icicles over a pool of near-freezing water."},
     {"Nitrogen lab", "Tanks at -200 degrees over a row of warm pools."}},
    {{"Hourglass", "Sand and salt, one grain at a time."},
     {"Power plant", "A furnace, a boiler and a wire with a gap in it."},
     {"Galton board", "Every pin sends a grain left or right. Watch the pile."},
     {"Zigzag", "Four materials slide down four sets of ramps."},
     {"Distillery", "Salt water in, fresh water out, salt left behind."},
     {"Rain maker", "Boil the sea, catch the steam, make it rain."},
     {"Glass works", "Sand falls through white heat and comes out as glass."},
     {"Smelter", "Light the fuse: thermite melts the scrap and it runs out."},
     {"Cascade", "Each basin fills, then spills into the next."},
     {"Mixing plant", "Three hoppers feed one tank."},
     {"Geyser", "Water drips on hot rock and blows back out."},
     {"Grain silos", "Knock out a wooden plug and watch it run."}},
    {{"Aquarium", "A glass tank with a castle. Don't crack it."},
     {"Fountain", "Water falls from bowl to bowl and round again."},
     {"Canal locks", "Three levels held by wooden gates."},
     {"Oil spill", "A leaking tanker on a calm sea."},
     {"Liquid layers", "Shaken up. Watch them sort themselves by weight."},
     {"Hot springs", "Warm pools on terraces, steam in the air."},
     {"Sunken city", "Old temples on the sea floor, still full of air."},
     {"Flood", "The river is rising and the town is low."},
     {"Acid lake", "It eats everything except glass."},
     {"Plumbing", "One tap, a lot of pipes. Follow the water."}},
    {{"City", "A skyline at night."},
     {"Castle", "Walls, towers and a moat."},
     {"Pyramids", "With a hidden chamber, of course."},
     {"Lighthouse", "Its lamp burns above a rocky shore."},
     {"Pirate ship", "Powder in the hold. What could go wrong?"},
     {"Space station", "Glass domes, batteries and fuel in orbit."},
     {"Temple", "Columns, steps and two eternal flames."},
     {"Treehouse", "Home, high up in a giant tree."},
     {"Farm", "A barn, a silo and fields ready to sprout."},
     {"Submarine", "Down deep, with air to spare."}},
    {{"Demolition", "Four towers, one fuse. Light it on the left."},
     {"Skyscraper", "One giant, wired from the ground up. Fuse on the left."},
     {"Bridge", "Charges on every pier. Light the fuse on the left."},
     {"Dam break", "A whole lake behind it, and C4 in its foot."},
     {"Chimneys", "They go down one after another. Fuse on the left."},
     {"Castle siege", "Powder tunnels under the walls. Fuse on the left."},
     {"Bank vault", "Metal, stone, and something shiny inside."},
     {"Water tower", "Cut its legs and get wet. Fuse on the left."},
     {"Stadium", "Final whistle for the old stands. Fuse on the left."},
     {"Launch pad", "A rocket full of fuel. It is not going to space."},
     {"Old factory", "Halls, chimneys, oil tanks. Fuse on the left."}},
    {{"Fireworks", "Seven tubes on one fuse. Light it on the left."},
     {"Powder kegs", "A cellar full of barrels. One spark is enough."},
     {"Fuse maze", "One way in. Several ways to go bang."},
     {"Nitro lake", "Please don't drop anything."},
     {"Minefield", "Hidden charges. Drop gravel, no, drop fire."},
     {"Chain reaction", "Each blast lights the next fuse."},
     {"Checkerboard", "C4 and stone, square by square."},
     {"Gas cavern", "Methane under the rock. Open it with a flame."},
     {"Thermite tower", "How many floors will it melt through?"},
     {"Grand finale", "Three rows of rockets, one after another."},
     {"Bomb shelter", "Is the bunker strong enough? Light the fuse and see."}},
    {{"Circuit board", "Live tracks. Join them to the powder with metal."},
     {"Switchboard", "Six open switches. Draw metal to close them."},
     {"Lightning rods", "Strike the towers with R3 or the Lightning tool."},
     {"Detonators", "Five charges, five gaps in five wires."},
     {"Spiral", "A spark takes about a minute to reach the middle."},
     {"Neon sign", "Letters that light up with every pulse."},
     {"Battery bank", "Everything runs from here. For now."},
     {"Pylons", "Power lines across the valley to a small town."},
     {"Tesla coils", "Metal balls on towers, and gas you can light."},
     {"Festive tree", "Metal garlands and one gap left in the wire. Oh dear."}},
    {{"Put it out", "Save the house. You have all the water you want."},
     {"Fill the pond", "Get the water from the tank to the pond. Don't spill it."},
     {"Reach the fuse", "Bring fire to the fuse inside the stone maze."},
     {"Save the village", "The lava comes from the left. Build something."},
     {"Fill the glass", "Fill it to the brim without spilling."},
     {"Break the vault", "Get the salt out of the metal box."},
     {"Close the circuit", "Join the battery to the fireworks across the pit."},
     {"Don't wake it", "Clear the lava round the bomb, gently."},
     {"Melt the gate", "Free the water. Only heat can open the ice gate."},
     {"Drain the tank", "Empty the acid tank and keep the wood dry."}}};
} // namespace

const Info &info(int group, int k) noexcept { return list[group][k]; }
int count(int group) noexcept
{
    int n = 0;
    while (n < group_max && list[group][n].name[0] != 0) ++n;
    return n;
}
int total() noexcept
{
    int n = 0;
    for (int c = 0; c < group_count; ++c) n += count(c);
    return n;
}

void load(World &w, int group, int k) noexcept
{
    clear(w);
    // Always drawn the same, so a map looks like its picture.
    const std::uint32_t seed = w.seed;
    w.seed = 0x9E3779B9U * static_cast<std::uint32_t>(group * group_max + k + 1) | 1U;
    Pen p{w};
    switch (group)
    {
    case Nature: if (k == 0) classic(w, 0); else nature(p, k); break;
    case Fires: if (k == 0) classic(w, 1); else fires(p, k); break;
    case Cold: cold(p, k); break;
    case Machines: if (k == 0) classic(w, 2); else if (k == 1) classic(w, 5); else machines(p, k); break;
    case Waters: waters(p, k); break;
    case Places: places(p, k); break;
    case Wrecking: if (k == 0) classic(w, 3); else wrecking(p, k); break;
    case Bangs: if (k == 0) classic(w, 4); else bangs(p, k); break;
    case Power: power(p, k); break;
    case Challenges: challenges(p, k); break;
    default: break;
    }
    w.seed = seed;
}

// ---- the pen ----
int Pen::r(int n) noexcept
{
    std::uint32_t s = w.seed;
    s ^= s << 13;
    s ^= s >> 17;
    s ^= s << 5;
    w.seed = s;
    return static_cast<int>((s >> 8) % static_cast<std::uint32_t>(n));
}
int Pen::type(int x, int y) const noexcept { return inside(x, y) ? static_cast<int>(w.cells[at(x, y)].type) : static_cast<int>(Wall); }
void Pen::pour(int x0, int y0, int x1, int y1, int t) noexcept
{
    for (int y = y0; y < y1; ++y)
        for (int x = x0; x < x1; ++x)
            if (type(x, y) == Empty) dot(x, y, t);
}
void Pen::frame(int x0, int y0, int x1, int y1, int k, int t) noexcept
{
    box(x0, y0, x1, y0 + k, t);
    tank(x0, y0, x1, y1, k, t);
}
void Pen::tank(int x0, int y0, int x1, int y1, int k, int t) noexcept
{
    box(x0, y1 - k, x1, y1, t);
    box(x0, y0, x0 + k, y1, t);
    box(x1 - k, y0, x1, y1, t);
}
void Pen::line(int x0, int y0, int x1, int y1, int q, int t) noexcept
{
    const int ax = std::abs(x1 - x0), ay = std::abs(y1 - y0), n = (ax > ay ? ax : ay) + 1;
    for (int k = 0; k <= n; ++k)
        for (int dy = -q; dy <= q; ++dy)
            for (int dx = -q; dx <= q; ++dx)
                if (dx * dx + dy * dy <= q * q + q) dot(x0 + (x1 - x0) * k / n + dx, y0 + (y1 - y0) * k / n + dy, t);
}
void Pen::disc(int cx, int cy, int rx, int ry, int t) noexcept
{
    for (int y = -ry; y <= ry; ++y)
        for (int x = -rx; x <= rx; ++x)
            if (x * x * ry * ry + y * y * rx * rx <= rx * rx * ry * ry) dot(cx + x, cy + y, t);
}
void Pen::ring(int cx, int cy, int q, int k, int t) noexcept
{
    for (int y = -q; y <= q; ++y)
        for (int x = -q; x <= q; ++x)
            if (const int d = x * x + y * y; d <= q * q && d > (q - k) * (q - k)) dot(cx + x, cy + y, t);
}
void Pen::roof(int cx, int y, int half, int h, int t) noexcept
{
    for (int k = 0; k < h; ++k) { const int a = half * (k + 1) / h; box(cx - a, y + k, cx + a, y + k + 1, t); }
}
void Pen::hills(int base, int height, int t, int skin, int phase) noexcept
{
    for (int x = 0; x < W; ++x)
    {
        const float f = static_cast<float>(x + phase * 97), a = static_cast<float>(height);
        const int y = static_cast<int>(static_cast<float>(base) + std::sin(f * 0.013F) * a * 0.65F + std::sin(f * 0.031F + 1.7F) * a * 0.35F);
        box(x, y, x + 1, y + skin, t);
        box(x, y + skin, x + 1, H, Stone);
    }
}
void Pen::slope(int x0, int y0, int x1, int y1, int t) noexcept
{
    for (int x = x0; x < x1; ++x) box(x, y0 + (y1 - y0) * (x - x0) / (x1 - x0), x + 1, H, t);
}
int Pen::top(int x) const noexcept
{
    int y = 0;
    while (y < H) { const Kind k = elements[type(x, y)].kind; if (k == Kind::Solid || k == Kind::Powder) break; ++y; }
    return y;
}
int Pen::soil(int x) const noexcept
{
    int y = top(x);
    while (y < H && (type(x, y) == Plant || type(x, y) == Wood || type(x, y) == Empty)) ++y;
    return y;
}
void Pen::spring(int x0, int y0, int x1, int y1, int t) noexcept
{
    box(x0, y0, x1, y1, Cloner);
    for (int y = y0; y < y1; ++y)
        for (int x = x0; x < x1; ++x)
            if (inside(x, y)) w.cells[at(x, y)].life = static_cast<std::int16_t>(t);
}
void Pen::temper(int x0, int y0, int x1, int y1, int degrees) noexcept
{
    for (int y = y0; y < y1; ++y)
        for (int x = x0; x < x1; ++x)
            if (type(x, y) != Empty && type(x, y) != Wall) w.cells[at(x, y)].temp = static_cast<std::int16_t>(degrees);
}
void Pen::light(int x0, int y0, int x1, int y1) noexcept
{
    for (int y = y0; y < y1; ++y)
        for (int x = x0; x < x1; ++x)
        {
            const int t = type(x, y);
            if (t == Empty) dot(x, y, Fire);
            else if (t == Wood || t == Coal || t == Fuse || t == Plant)
                w.cells[at(x, y)].life = static_cast<std::int16_t>(t == Coal ? 900 + r(900) : t == Wood ? 250 + r(200) : t == Fuse ? 9 : 30);
        }
}
void Pen::tree(int x, int h) noexcept
{
    const int y = soil(x), up = y - h, q = h / 3;
    line(x, y + 8, x, up, 1 + h / 30, Wood);
    line(x, up + h / 3, x - h / 4, up + 4, h / 40, Wood);
    line(x, up + h / 4, x + h / 4, up + 2, h / 40, Wood);
    const int leaf[4][3] = {{-h / 4, 0, q * 3 / 4}, {h / 4, -2, q * 3 / 4}, {0, -q / 2, q}, {0, q / 3, q * 2 / 3}};
    for (const auto &l : leaf)
        for (int b = -l[2]; b <= l[2]; ++b)
            for (int a = -l[2]; a <= l[2]; ++a)
                if (a * a + b * b < l[2] * l[2] && type(x + l[0] + a, up + l[1] + b) == Empty && r(7) != 0) dot(x + l[0] + a, up + l[1] + b, Plant);
}
void Pen::pine(int x, int h, bool snowy) noexcept
{
    const int y = soil(x);
    line(x, y + 6, x, y - h / 3, 1, Wood);
    for (int k = 0; k < 3; ++k)
    {
        const int tip = y - h + k * h / 5, half = h / 7 + k * h / 16;
        roof(x, tip, half, h * 2 / 5, Plant);
        if (snowy) roof(x, tip, half / 3 + 1, h / 8, Snow);
    }
}
void Pen::palm(int x, int h, int lean) noexcept
{
    const int y = soil(x), up = y - h;
    line(x, y + 8, x + lean / 3, y - h / 2, 1, Wood);
    line(x + lean / 3, y - h / 2, x + lean, up, 1, Wood);
    for (int side = -1; side <= 1; side += 2)
    {
        line(x + lean, up, x + lean + side * 12, up - 6, 1, Plant);
        line(x + lean + side * 12, up - 6, x + lean + side * 24, up + 4, 1, Plant);
        line(x + lean, up, x + lean + side * 15, up + 9, 1, Plant);
    }
}
void Pen::house(int x, int y, int wide, int h, int wall, int roofing) noexcept
{
    frame(x, y - h, x + wide, y, 3, wall);
    roof(x + wide / 2, y - h - wide / 3, wide / 2 + 5, wide / 3, roofing);
    box(x + wide / 2 - 4, y - 14, x + wide / 2 + 4, y - 3, Wood);
    for (const int a : {x + 3, x + wide - 11})
        if (wide > 44) box(a, y - h + 9, a + 8, y - h + 17, Glass);
}
void Pen::block(int x, int y, int wide, int floors, int wall) noexcept
{
    for (int k = 1; k <= floors; ++k)
    {
        const int a = y - k * 18;
        frame(x, a, x + wide, a + 18, 3, wall);
        for (int q = x + 7; q + 6 < x + wide; q += 12) box(q, a + 5, q + 6, a + 15, Glass);
    }
}
void Pen::sow(int n, int x0, int x1) noexcept
{
    for (int k = 0; k < n; ++k) { const int x = x0 + r(x1 - x0); dot(x, soil(x) - 1, Seed); }
}
void Pen::snowfall(int x0, int x1, int depth) noexcept
{
    for (int x = x0; x < x1; ++x) { const int y = top(x); box(x, y - depth, x + 1, y, Snow); }
}
} // namespace grain::maps
