// Grainfall - the falling sand world.
// SPDX-License-Identifier: GPL-3.0-or-later
#include "sim.hpp"

#include <cmath>
#include <cstdlib>
#include <cstring>
#include <initializer_list>

namespace grain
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
// True n times in 65536.
inline bool odds(World &w, unsigned n) noexcept { return (rnd(w) >> 16) < n; }
inline float unit(World &w) noexcept { return static_cast<float>(rnd(w) >> 8) * (1.0F / 16777216.0F); }
inline float both(World &w) noexcept { return unit(w) * 2.0F - 1.0F; }
inline int air_at(int i) noexcept
{
    const int y = i / S - 1, x = i % S - 1;
    return (y / AB + 1) * AS + x / AB + 1;
}
inline int air_xy(int x, int y) noexcept { return (y / AB + 1) * AS + x / AB + 1; }
inline Kind kind(const Cell &c) noexcept { return elements[c.type].kind; }

constexpr int around[8] = {-S, S, -1, 1, -S - 1, -S + 1, S - 1, S + 1};

Cell make(World &w, int type) noexcept
{
    Cell c{};
    c.type = static_cast<std::uint8_t>(type);
    c.shade = static_cast<std::uint8_t>(rnd(w) >> 24);
    c.tick = static_cast<std::uint8_t>(w.tick);
    c.temp = elements[type].start;
    const int r = static_cast<int>(rnd(w) >> 16);
    if (type == Fire)
        c.life = static_cast<std::int16_t>(24 + r % 34);
    else if (type == Smoke)
        c.life = static_cast<std::int16_t>(120 + r % 220);
    return c;
}
// Changes what a cell is and keeps its temperature.
inline void become(World &w, Cell &c, int type) noexcept
{
    const std::int16_t t = c.temp;
    const std::uint8_t v = c.vel;
    c = make(w, type);
    c.temp = t;
    c.vel = v;
}
inline void swap_cells(World &w, int a, int b) noexcept
{
    const Cell c = w.cells[a];
    w.cells[a] = w.cells[b];
    w.cells[b] = c;
    w.cells[b].tick = static_cast<std::uint8_t>(w.tick);
    w.cells[a].tick = static_cast<std::uint8_t>(w.tick);
}
inline bool open(const Cell &c) noexcept
{
    const Kind k = kind(c);
    return k == Kind::None || k == Kind::Gas;
}

void add_flyer(World &w, const Flyer &f) noexcept
{
    if (w.flyer_count < flyer_max)
        w.flyers[w.flyer_count++] = f;
}

inline void add_blast(World &w, int i, float units) noexcept
{
    const int y = i / S - 1, x = i % S - 1;
    w.blast[(y / 8) * (W / 8) + x / 8] += units;
}

inline bool burns(int type) noexcept { return elements[type].flame != 0; }

// Sets a cell alight. What that means depends on what it is.
void ignite(World &w, int i) noexcept
{
    Cell &c = w.cells[i];
    const int r = static_cast<int>(rnd(w) >> 16);
    switch (c.type)
    {
    case Wood: if (c.life <= 0) c.life = static_cast<std::int16_t>(200 + r % 260); break;
    case Coal: if (c.life <= 0) c.life = static_cast<std::int16_t>(900 + r % 900); break;
    case Plant: case Flower: case Seed:
        if (c.type != Seed && c.life < 0) c.life = 0;
        if (c.life <= 0) c.life = static_cast<std::int16_t>(16 + r % 30);
        break;
    case Fuse: if (c.life <= 0) c.life = 9; break;
    case Thermite: if (c.life <= 0) c.life = static_cast<std::int16_t>(70 + r % 80); break;
    case C4: case Nitro: if (c.life <= 0) c.life = static_cast<std::int16_t>(1 + r % 5); break;
    case Oil:
        c = make(w, Fire);
        c.life = static_cast<std::int16_t>(70 + r % 80);
        break;
    case Methane:
        c = make(w, Fire);
        c.temp = 1300;
        w.pressure[air_at(i)] += 0.35F;
        break;
    case Gunpowder:
        c = make(w, Fire);
        c.temp = 1400;
        w.pressure[air_at(i)] += 0.8F;
        add_blast(w, i, 0.35F);
        break;
    case Firework:
        if (r % 7 == 0)
        {
            Flyer f{};
            f.x = static_cast<float>(i % S - 1);
            int from = i, up = 0;
            while (up < 60 && from > 2 * S && !open(w.cells[from]) && kind(w.cells[from]) != Kind::Solid) { from -= S; ++up; }
            f.y = static_cast<float>(from / S - 1);
            f.vx = both(w) * 0.7F;
            f.vy = -4.6F - unit(w) * 1.6F;
            f.life = static_cast<std::int16_t>(34 + r % 22);
            f.what = Flyer::Rocket;
            f.r = 255; f.g = 210; f.b = 140;
            add_flyer(w, f);
            w.events.pops++;
        }
        c = make(w, r % 3 == 0 ? Fire : Smoke);
        break;
    default: break;
    }
}

// Changes of state with temperature. True if the cell became something else.
bool change_state(World &w, Cell &c, int i) noexcept
{
    const int t = c.temp;
    switch (c.type)
    {
    case Water:
        if (t > 100) { become(w, c, Steam); c.temp = 125; w.pressure[air_at(i)] += 0.12F; return true; }
        if (t < 0) { become(w, c, Ice); return true; }
        break;
    case SaltWater:
        if (t > 106)
        {
            const bool salt = odds(w, 20000);
            become(w, c, salt ? Salt : Steam);
            c.temp = 125;
            return true;
        }
        if (t < -21) { become(w, c, Ice); return true; }
        break;
    case Ice: case Snow:
        if (t > 2) { become(w, c, Water); return true; }
        break;
    case Steam:
        if (t < 60) { become(w, c, Water); return true; }
        break;
    case Lava:
        if (t < 760) { become(w, c, Stone); return true; }
        break;
    case Stone: case Gravel: case Dirt: case Mud:
        if (t > 1250) { become(w, c, Lava); return true; }
        if (c.type == Mud && t > 70 && odds(w, 1500)) { become(w, c, Dirt); return true; }
        break;
    case Sand: case Glass:
        if (t > 1620) { become(w, c, MoltenGlass); return true; }
        break;
    case MoltenGlass:
        if (t < 900) { become(w, c, Glass); return true; }
        break;
    case Metal: case Scrap:
        if (t > 1540) { become(w, c, MoltenMetal); return true; }
        break;
    case MoltenMetal:
        if (t < 1350) { become(w, c, Metal); return true; }
        break;
    case LiquidN2:
        if (t > -190) { w.pressure[air_at(i)] += 0.1F; c = Cell{}; return true; }
        break;
    case Nitro:
        if (t > 160) ignite(w, i);
        break;
    case Wood: case Coal: case Plant: case Flower: case Seed: case Oil: case Methane:
    case Gunpowder: case C4: case Fuse: case Firework:
        if (t > 420 && c.life <= 0 && odds(w, 6000)) { ignite(w, i); return true; }
        break;
    case Thermite:
        if (t > 900 && c.life <= 0) ignite(w, i);
        break;
    default: break;
    }
    return false;
}

// Solids, coal and the like that keep their place while they burn.
bool burn(World &w, int i) noexcept
{
    Cell &c = w.cells[i];
    const int hot = c.type == Thermite ? 2900 : c.type == Coal ? 1000 : 750;
    c.temp = static_cast<std::int16_t>(c.temp + (hot - c.temp) / 8);
    w.events.fire++;
    if (c.type == Fuse) // runs along at a steady pace
        for (int k = 0; k < 4; ++k)
            if (w.cells[i + around[k]].type == Fuse && odds(w, 26000)) ignite(w, i + around[k]);
    const int n = i + around[rnd(w) >> 29];
    Cell &o = w.cells[n];
    if (o.type == Empty)
    {
        const unsigned flames = c.type == Coal ? 2600U : c.type == Fuse ? 30000U : 12000U;
        if (odds(w, flames))
        {
            o = make(w, Fire);
            if (c.type == Thermite) o.temp = 2600;
        }
    }
    else if (burns(o.type))
    {
        if (odds(w, elements[o.type].flame * 90U)) ignite(w, n);
    }
    else if ((o.type == Water || o.type == SaltWater || o.type == Mud) && c.type != Thermite && c.type != Fuse)
    {
        c.life = 0; // doused
        c.temp = 60;
        return false;
    }
    if (--c.life <= 0)
    {
        const bool ash = (c.type == Wood && odds(w, 16000)) || (c.type == Coal && odds(w, 30000));
        if (c.type == Thermite)
            become(w, c, odds(w, 20000) ? MoltenMetal : Smoke);
        else if (ash)
            become(w, c, Ash);
        else
            c = make(w, odds(w, 30000) ? Smoke : Fire);
        return true;
    }
    return false;
}

void grow(World &w, int i) noexcept
{
    // life < 0: a growing tip with that many cells to go.
    Cell &c = w.cells[i];
    if (!odds(w, 9000)) return;
    const int left = -c.life - 1;
    c.life = 0;
    if (left <= 0)
    {
        // Bloom: a ring of petals round a pale centre.
        const std::uint8_t hue = static_cast<std::uint8_t>(rnd(w) >> 24);
        const int x = i % S - 1, y = i / S - 1, big = 2 + (hue & 1);
        for (int dy = -big; dy <= big; ++dy)
            for (int dx = -big; dx <= big; ++dx)
            {
                const int d = dx * dx + dy * dy;
                if (d > big * big + 1 || !inside(x + dx, y + dy)) continue;
                Cell &p = w.cells[at(x + dx, y + dy)];
                if (!open(p) && p.type != Plant) continue;
                p = make(w, Flower);
                p.vel = d <= 1 ? 255 : hue | 1; // a flower never falls: vel holds its colour
                if (d > 1 && p.vel == 255) p.vel = 253;
            }
        return;
    }
    const int sway = static_cast<int>(rnd(w) >> 29);
    const int tries[3] = {-S + (sway == 0 ? -1 : sway == 1 ? 1 : 0), -S, -S + (sway & 1 ? 1 : -1)};
    for (const int d : tries)
    {
        Cell &o = w.cells[i + d];
        if (open(o) || kind(o) == Kind::Liquid)
        {
            o = make(w, Plant);
            o.life = static_cast<std::int16_t>(-left);
            if (left % 9 == 4) // a leaf
            {
                Cell &leaf = w.cells[i + (sway & 1 ? 1 : -1)];
                if (open(leaf)) leaf = make(w, Plant);
            }
            return;
        }
    }
}

// Contact with one random neighbour. True if the cell is gone or must not move this step.
bool react(World &w, int i) noexcept
{
    Cell &c = w.cells[i];
    const int n = i + around[rnd(w) >> 29];
    Cell &o = w.cells[n];
    switch (c.type)
    {
    case Fire:
        w.events.fire++;
        if (o.type == Water || o.type == SaltWater)
        {
            o.temp = static_cast<std::int16_t>(o.temp + 25);
            c = odds(w, 20000) ? make(w, Steam) : Cell{};
            return true;
        }
        if (burns(o.type) && odds(w, elements[o.type].flame * 220U)) ignite(w, n);
        w.vy[air_at(i)] -= 0.012F;
        if (--c.life <= 0)
        {
            c = odds(w, 16000) ? make(w, Smoke) : Cell{};
            return true;
        }
        return false;
    case Smoke:
        if (--c.life <= 0) { c = Cell{}; return true; }
        return false;
    case Lava: case MoltenGlass: case MoltenMetal:
        if (burns(o.type) && odds(w, 9000)) ignite(w, n);
        else if (o.type == Empty && odds(w, 60)) o = make(w, Fire);
        return false;
    case Acid:
        if (o.type == Water || o.type == SaltWater) { if (odds(w, 500)) become(w, c, Water); return false; }
        if (o.type == Empty || o.type == Wall || o.type == Glass || o.type == Acid || o.type == Cloner ||
            o.type == Void || o.type == MoltenGlass || kind(o) == Kind::Gas)
            return false;
        if (odds(w, kind(o) == Kind::Solid ? 2600 : 5000))
        {
            o = odds(w, 9000) ? make(w, Smoke) : Cell{};
            if (odds(w, 24000)) { c = Cell{}; return true; }
        }
        return false;
    case Salt:
        if (o.type == Water && odds(w, 2200)) { become(w, o, SaltWater); c = Cell{}; return true; }
        if ((o.type == Ice || o.type == Snow) && odds(w, 1200)) { become(w, o, SaltWater); o.temp = 3; }
        return false;
    case Dirt:
        if (o.type == Water && odds(w, 3500)) { o = Cell{}; become(w, c, Mud); }
        return false;
    case Mud:
        // Water soaks through mud into the dirt below it.
        if (o.type == Dirt && odds(w, 30)) { become(w, o, Mud); become(w, c, Dirt); }
        return false;
    case Seed:
        if (c.life > 0) return burn(w, i);
        {
            const int under = w.cells[i + S].type;
            if ((under == Mud && odds(w, 900)) || (under == Dirt && odds(w, 160)))
            {
                const int height = 14 + static_cast<int>(rnd(w) >> 16) % 46;
                c = make(w, Plant);
                c.life = static_cast<std::int16_t>(-height);
                return true;
            }
        }
        return false;
    case Coal: case Thermite:
        return c.life > 0 && burn(w, i);
    case Nitro:
        if (c.life > 0 && --c.life <= 0)
        {
            add_blast(w, i, 5.0F);
            c = make(w, Fire);
            return true;
        }
        return false;
    default: return false;
    }
}

void step_solid(World &w, int i) noexcept
{
    Cell &c = w.cells[i];
    switch (c.type)
    {
    case Wood: case Fuse: case Flower:
        if (c.life > 0) burn(w, i);
        break;
    case Plant:
        if (c.life > 0) { burn(w, i); break; }
        if (c.life < 0) { grow(w, i); break; }
        if ((rnd(w) >> 28) == 0)
        {
            const int n = i + around[rnd(w) >> 29];
            if (w.cells[n].type == Water && odds(w, 9000))
                w.cells[n] = make(w, Plant);
        }
        break;
    case C4:
        if (c.life > 0 && --c.life <= 0)
        {
            add_blast(w, i, 4.0F);
            c = make(w, Fire);
        }
        break;
    case Metal:
        // life 7..1: a spark passing (7, 6), then a rest in which it can't return.
        if (c.life > 0)
        {
            if (c.life == 6)
            {
                for (int k = 0; k < 4; ++k)
                {
                    const int n = i + around[k];
                    Cell &o = w.cells[n];
                    if (o.type == Metal && o.life == 0) { o.life = 7; o.tick = static_cast<std::uint8_t>(w.tick); }
                    else if (burns(o.type) && odds(w, 30000)) ignite(w, n);
                }
            }
            --c.life;
        }
        break;
    case Battery:
        if ((w.tick & 63U) == 0)
            for (int k = 0; k < 4; ++k)
            {
                Cell &o = w.cells[i + around[k]];
                if (o.type == Metal && o.life == 0) o.life = 7;
            }
        break;
    case Cloner:
    {
        const int n = i + around[rnd(w) >> 29];
        Cell &o = w.cells[n];
        if (c.life == 0)
        {
            if (o.type != Empty && o.type != Wall && o.type != Cloner && o.type != Void) c.life = o.type;
            else if (o.type == Cloner && o.life != 0) c.life = o.life;
        }
        else if (o.type == Empty && odds(w, 9000))
            o = make(w, c.life);
        break;
    }
    case Void:
        for (int k = 0; k < 4; ++k)
        {
            Cell &o = w.cells[i + around[k]];
            if (o.type != Empty && kind(o) != Kind::Solid) o = Cell{};
        }
        break;
    default: break;
    }
}

// Moving air carries loose grains. True if it moved this one.
bool carried(World &w, int i, int x, int y, int wind) noexcept
{
    const int a = air_xy(x, y);
    const float fx = w.vx[a] * static_cast<float>(wind) * 0.02F;
    const float fy = w.vy[a] * static_cast<float>(wind) * 0.02F;
    if (std::fabs(fx) + std::fabs(fy) < 0.12F) return false;
    int dx = static_cast<int>(std::floor(fx + unit(w)));
    int dy = static_cast<int>(std::floor(fy + unit(w)));
    dx = dx > 8 ? 8 : dx < -8 ? -8 : dx;
    dy = dy > 8 ? 8 : dy < -8 ? -8 : dy;
    if (dx == 0 && dy == 0) return false;
    const int ax = dx < 0 ? -dx : dx, ay = dy < 0 ? -dy : dy, n = ax > ay ? ax : ay;
    int from = i;
    for (int k = 1; k <= n; ++k)
    {
        const int to = i + (dy * k / n) * S + dx * k / n;
        if (to == from) continue;
        if (w.cells[to].type != Empty) break;
        from = to;
    }
    if (from == i) return false;
    swap_cells(w, i, from);
    return true;
}

// Can something of this density sink into that cell?
inline bool sinks(World &w, int density, const Cell &t) noexcept
{
    const Kind k = kind(t);
    if (k == Kind::None || k == Kind::Gas) return true;
    return k == Kind::Liquid && elements[t.type].density < density && (rnd(w) >> 30) != 0;
}

// Falls as far as its speed takes it. Returns the new place.
int fall(World &w, int i, int density) noexcept
{
    int v = w.cells[i].vel + 2;
    if (v > 40) v = 40;
    int n = v >> 3;
    if (n < 1) n = 1;
    int p = i;
    while (n-- > 0 && sinks(w, density, w.cells[p + S]))
    {
        const bool wet = kind(w.cells[p + S]) == Kind::Liquid;
        swap_cells(w, p, p + S);
        p += S;
        if (wet) { v = 6; break; }
    }
    w.cells[p].vel = static_cast<std::uint8_t>(p == i ? 0 : v);
    return p;
}

void step_powder(World &w, int i) noexcept
{
    const Element &e = elements[w.cells[i].type];
    const bool mud = w.cells[i].type == Mud;
    int p = fall(w, i, e.density);
    if (p == i)
    {
        if (mud && (rnd(w) >> 29) != 0) return;
        const int side = (rnd(w) >> 31) != 0 ? 1 : -1;
        for (const int d : {side, -side})
            if (open(w.cells[i + d]) || kind(w.cells[i + d]) == Kind::Liquid)
                if (sinks(w, e.density, w.cells[i + S + d]))
                {
                    swap_cells(w, i, i + S + d);
                    p = i + S + d;
                    break;
                }
    }
    if (p != i) w.events.powder++;
}

void step_liquid(World &w, int i) noexcept
{
    const Element &e = elements[w.cells[i].type];
    if (e.spread <= 3 && (rnd(w) >> 30) >= static_cast<unsigned>(e.spread)) return; // thick
    const int p = fall(w, i, e.density);
    if (p != i) { w.events.liquid++; return; }
    // Bit 0 of shade is the way it is flowing.
    int side = (w.cells[i].shade & 1) != 0 ? 1 : -1;
    for (int go = 0; go < 2; ++go, side = -side)
    {
        if (sinks(w, e.density, w.cells[i + S + side]) && open(w.cells[i + side]))
        {
            swap_cells(w, i, i + S + side);
            w.cells[i + S + side].shade = static_cast<std::uint8_t>((w.cells[i + S + side].shade & 0xFE) | (side > 0));
            w.events.liquid++;
            return;
        }
        int best = i;
        for (int k = 1; k <= e.spread; ++k)
        {
            const int t = i + side * k;
            if (!open(w.cells[t])) break;
            best = t;
            if (open(w.cells[t + S])) break;
        }
        if (best != i)
        {
            swap_cells(w, i, best);
            w.cells[best].shade = static_cast<std::uint8_t>((w.cells[best].shade & 0xFE) | (side > 0));
            return;
        }
    }
    // Two liquids side by side mix a little, so layers settle by weight.
    Cell &o = w.cells[i + side];
    if (kind(o) == Kind::Liquid && o.type != w.cells[i].type && (rnd(w) >> 30) == 0) swap_cells(w, i, i + side);
}

void step_gas(World &w, int i) noexcept
{
    const Cell c = w.cells[i];
    const int weight = elements[c.type].density;
    const std::uint32_t r = rnd(w);
    int d;
    // Lighter gases go up more often; the rest is drifting about.
    if (static_cast<int>(r & 31U) < -weight + 4)
        d = -S + static_cast<int>((r >> 8) % 3U) - 1;
    else
        d = around[(r >> 12) & 7U];
    Cell &o = w.cells[i + d];
    if (o.type == Empty) { swap_cells(w, i, i + d); return; }
    if (kind(o) == Kind::Gas && elements[o.type].density > weight && d < 0) swap_cells(w, i, i + d);
    // Bubbles up through liquids.
    Cell &up = w.cells[i - S];
    if (kind(up) == Kind::Liquid && (r >> 28) < 9U && w.cells[i].type == c.type) swap_cells(w, i, i - S);
}

inline void pass_heat(Cell &a, Cell &b) noexcept
{
    const int d = a.temp - b.temp;
    if (d > -2 && d < 2) return;
    const int ka = elements[a.type].conduct, kb = elements[b.type].conduct;
    const int q = d * (ka < kb ? ka : kb) / 600; // up to 0.42 of the difference
    a.temp = static_cast<std::int16_t>(a.temp - q);
    b.temp = static_cast<std::int16_t>(b.temp + q);
}

void step_heat(World &w) noexcept
{
    // Each step exchanges heat between one half of the sideways and vertical pairs.
    const int odd = static_cast<int>(w.tick & 1U);
    for (int y = 0; y < H; ++y)
    {
        Cell *row = &w.cells[at(0, y)];
        for (int x = (y + odd) & 1; x < W; x += 2)
        {
            Cell &c = row[x];
            if (elements[c.type].conduct == 0) continue;
            if (row[x + 1].type != Empty) pass_heat(c, row[x + 1]);
            if (row[x + S].type != Empty) pass_heat(c, row[x + S]);
        }
    }
}

void step_air(World &w) noexcept
{
    for (int y = 1; y < AH - 1; ++y)
        for (int x = 1; x < AS - 1; ++x)
        {
            const int a = y * AS + x;
            const float dp = (w.vx[a - 1] - w.vx[a]) + (w.vy[a - AS] - w.vy[a]);
            w.pressure[a] = w.pressure[a] * 0.988F + dp * 0.3F;
        }
    for (int y = 1; y < AH - 1; ++y)
        for (int x = 1; x < AS - 1; ++x)
        {
            const int a = y * AS + x;
            float vx = w.vx[a] * 0.95F + (w.pressure[a] - w.pressure[a + 1]) * 0.4F;
            float vy = w.vy[a] * 0.95F + (w.pressure[a] - w.pressure[a + AS]) * 0.4F;
            // A little smearing keeps it stable and makes puffs round.
            vx += ((w.vx[a - 1] + w.vx[a + 1] + w.vx[a - AS] + w.vx[a + AS]) * 0.25F - vx) * 0.12F;
            vy += ((w.vy[a - 1] + w.vy[a + 1] + w.vy[a - AS] + w.vy[a + AS]) * 0.25F - vy) * 0.12F;
            const bool block = w.solid[a] > 7;
            if (block || w.solid[a + 1] > 7) vx = 0.0F;
            if (block || w.solid[a + AS] > 7) vy = 0.0F;
            if (block) w.pressure[a] *= 0.9F;
            // Keeps tiny numbers out: denormals are slow.
            w.vx[a] = std::fabs(vx) < 1e-4F ? 0.0F : vx > 40.0F ? 40.0F : vx < -40.0F ? -40.0F : vx;
            w.vy[a] = std::fabs(vy) < 1e-4F ? 0.0F : vy > 40.0F ? 40.0F : vy < -40.0F ? -40.0F : vy;
            if (std::fabs(w.pressure[a]) < 1e-4F) w.pressure[a] = 0.0F;
        }
}

void hue(int h, std::uint8_t &r, std::uint8_t &g, std::uint8_t &b) noexcept
{
    constexpr std::uint8_t c[8][3] = {{255, 90, 90}, {255, 180, 60}, {255, 240, 120}, {110, 255, 130},
                                      {90, 220, 255}, {120, 140, 255}, {230, 110, 255}, {255, 255, 255}};
    r = c[h & 7][0]; g = c[h & 7][1]; b = c[h & 7][2];
}

void step_flyers(World &w) noexcept
{
    int keep = 0;
    const int count = w.flyer_count; // rockets that burst add more behind these
    for (int k = 0; k < w.flyer_count; ++k)
    {
        Flyer f = w.flyers[k];
        if (k >= count) { w.flyers[keep++] = f; continue; }
        bool alive = true;
        f.vy += f.what == Flyer::Rocket ? 0.04F : 0.11F;
        const float drag = f.what == Flyer::Spark ? 0.965F : 0.995F;
        f.vx *= drag;
        f.vy *= drag;
        const float far = std::fabs(f.vx) > std::fabs(f.vy) ? std::fabs(f.vx) : std::fabs(f.vy);
        const int n = static_cast<int>(far) + 1;
        const float dx = f.vx / static_cast<float>(n), dy = f.vy / static_cast<float>(n);
        for (int s = 0; s < n; ++s)
        {
            const int nx = static_cast<int>(std::floor(f.x + dx)), ny = static_cast<int>(std::floor(f.y + dy));
            const bool in = inside(nx, ny);
            if (!in || !open(w.cells[at(nx, ny)]))
            {
                alive = false;
                const int ox = static_cast<int>(std::floor(f.x)), oy = static_cast<int>(std::floor(f.y));
                if (f.what == Flyer::Debris && inside(ox, oy))
                {
                    // Land in the last free place, or the nearest one above it.
                    for (int up = 0; up < 12 && oy - up >= 0; ++up)
                    {
                        Cell &c = w.cells[at(ox, oy - up)];
                        if (!open(c)) continue;
                        c = f.cell;
                        c.tick = static_cast<std::uint8_t>(w.tick);
                        break;
                    }
                }
                else if (in && f.what == Flyer::Spark && burns(w.cells[at(nx, ny)].type) && odds(w, 9000))
                    ignite(w, at(nx, ny));
                break;
            }
            f.x += dx;
            f.y += dy;
        }
        if (alive && f.what != Flyer::Debris && --f.life <= 0)
        {
            alive = false;
            if (f.what == Flyer::Rocket)
            {
                w.events.booms++;
                w.events.pops++;
                if (w.events.boom < 0.22F)
                {
                    w.events.boom = 0.22F;
                    w.events.boom_x = f.x / (W / 2.0F) - 1.0F;
                }
                const int h1 = static_cast<int>(rnd(w) >> 29), h2 = static_cast<int>(rnd(w) >> 29);
                const float size = 1.6F + unit(w) * 1.6F;
                for (int q = 0; q < 110; ++q)
                {
                    Flyer s{};
                    const float a = unit(w) * 6.2832F;
                    const float v = size * std::sqrt(0.35F + 0.65F * unit(w));
                    s.x = f.x;
                    s.y = f.y;
                    s.vx = std::cos(a) * v + f.vx * 0.3F;
                    s.vy = std::sin(a) * v + f.vy * 0.3F;
                    s.life = static_cast<std::int16_t>(36 + (rnd(w) >> 27));
                    s.what = Flyer::Spark;
                    hue(q % 3 == 0 ? h2 : h1, s.r, s.g, s.b);
                    add_flyer(w, s);
                }
            }
        }
        else if (alive && f.what == Flyer::Rocket && (rnd(w) >> 31) == 0)
        {
            Cell &c = w.cells[at(static_cast<int>(f.x), static_cast<int>(f.y))];
            if (c.type == Empty)
            {
                c = make(w, odds(w, 30000) ? Fire : Smoke);
                c.life = 14;
            }
        }
        if (alive) w.flyers[keep++] = f;
    }
    w.flyer_count = keep;
}

void step_blasts(World &w) noexcept
{
    // The strongest few each step; the rest go off in the next ones.
    for (int left = 6; left > 0; --left)
    {
        int best = -1;
        float most = 3.0F;
        for (int k = 0; k < (W / 8) * (H / 8); ++k)
            if (w.blast[k] > most) { most = w.blast[k]; best = k; }
        if (best < 0) break;
        w.blast[best] = 0.0F;
        const int x = best % (W / 8) * 8 + 4, y = best / (W / 8) * 8 + 4;
        explode(w, x, y, 6.0F + 2.6F * std::sqrt(most));
    }
    for (float &b : w.blast) b *= 0.96F;
}
// What a solid breaks into.
int rubble(int type) noexcept
{
    switch (type)
    {
    case Stone: return Gravel;
    case Glass: return Sand;
    case Metal: case Battery: return Scrap;
    case Ice: return Snow;
    case C4: return Gunpowder;
    default: return elements[type].kind == Kind::Solid ? static_cast<int>(Ash) : type;
    }
}

// After explosions: structures they touched that no longer stand on anything come down.
// Only those, so that a platform drawn in mid-air stays where it was put.
void collapse(World &w) noexcept
{
    static std::uint8_t seen[cell_total]; // 1: stands, 2: checked, falls
    static int stack[cell_total];
    std::memset(seen, 0, sizeof seen);
    const auto spread = [&w](int top, std::uint8_t mark, int first) {
        for (int k = first; k < top; ++k)
            for (int n = 0; n < 4; ++n)
            {
                const int o = stack[k] + around[n];
                if (seen[o] != 0 || kind(w.cells[o]) != Kind::Solid) continue;
                const int ox = o % S, oy = o / S;
                if (ox == 0 || oy == 0 || ox == S - 1 || oy == H + 1) continue;
                seen[o] = mark;
                stack[top++] = o;
            }
        return top;
    };
    int count = 0;
    for (int y = 0; y < H; ++y)
        for (int x = 0; x < W; ++x)
        {
            const int i = at(x, y);
            if (kind(w.cells[i]) != Kind::Solid) continue;
            // Ground is a pile some cells deep; a bit of rubble flying past holds nothing up.
            bool ground = y + 6 < H;
            for (int k = 1; k <= 6 && ground; ++k) ground = kind(w.cells[i + k * S]) == Kind::Powder;
            if (y == H - 1 || x == 0 || x == W - 1 || y == 0 || w.cells[i].type == Wall || w.cells[i].type == Cloner ||
                w.cells[i].type == Void || ground)
            {
                seen[i] = 1;
                stack[count++] = i;
            }
        }
    (void)spread(count, 1, 0);
    count = 0;
    for (int y = w.hurt_y0 < 0 ? 0 : w.hurt_y0; y <= w.hurt_y1 && y < H; ++y)
        for (int x = w.hurt_x0 < 0 ? 0 : w.hurt_x0; x <= w.hurt_x1 && x < W; ++x)
        {
            const int i = at(x, y);
            if (seen[i] != 0 || kind(w.cells[i]) != Kind::Solid) continue;
            seen[i] = 2;
            stack[count++] = i;
        }
    count = spread(count, 2, 0);
    for (int k = 0; k < count && w.flyer_count < flyer_max; ++k)
    {
        Cell &c = w.cells[stack[k]];
        Flyer f{};
        f.cell = make(w, rubble(c.type));
        f.cell.temp = c.temp;
        f.x = static_cast<float>(stack[k] % S - 1) + 0.5F;
        f.y = static_cast<float>(stack[k] / S - 1) + 0.5F;
        f.vx = both(w) * 0.35F;
        f.vy = both(w) * 0.25F;
        f.what = Flyer::Debris;
        const Element &e = elements[f.cell.type];
        f.r = e.r; f.g = e.g; f.b = e.b;
        add_flyer(w, f);
        c = Cell{};
    }
    if (count > 400 && w.events.boom < 0.35F) w.events.boom = 0.35F;
}
} // namespace

void clear(World &w) noexcept
{
    const std::uint32_t seed = w.seed;
    std::memset(&w, 0, sizeof w);
    w.seed = seed != 0 ? seed : 0x9E3779B9U;
    for (int x = 0; x < S; ++x)
        w.cells[x].type = w.cells[(H + 1) * S + x].type = Wall;
    for (int y = 0; y < H + 2; ++y)
        w.cells[y * S].type = w.cells[y * S + W + 1].type = Wall;
}

void put(World &w, int x, int y, int type) noexcept
{
    if (inside(x, y)) w.cells[at(x, y)] = type == Empty ? Cell{} : make(w, type);
}

void fill(World &w, int x0, int y0, int x1, int y1, int type) noexcept
{
    for (int y = y0; y < y1; ++y)
        for (int x = x0; x < x1; ++x) put(w, x, y, type);
}

void step(World &w) noexcept
{
    ++w.tick;
    w.events = Events{};
    const auto now = static_cast<std::uint8_t>(w.tick);
    std::memset(w.solid, 0, sizeof w.solid);
    int grains = 0;
    // From the bottom up, so a falling column moves as one. Left/right order changes
    // each step, or everything would lean one way.
    const bool leftward = (w.tick & 1U) != 0;
    for (int y = H - 1; y >= 0; --y)
    {
        const int row = at(0, y), air_row = (y / AB + 1) * AS + 1;
        for (int k = 0; k < W; ++k)
        {
            const int x = leftward ? W - 1 - k : k;
            const int i = row + x;
            Cell &c = w.cells[i];
            if (c.type == Empty) continue;
            ++grains;
            const Kind what = elements[c.type].kind;
            if (what == Kind::Solid) w.solid[air_row + x / AB]++;
            if (c.type == Wall || c.tick == now) continue;
            c.tick = now;
            // Hot things cool where they touch the open air.
            if (c.temp > ambient + 4)
            {
                const std::uint32_t r = rnd(w);
                if (w.cells[i + around[r >> 29]].type == Empty)
                {
                    const int d = c.temp - ambient;
                    c.temp = static_cast<std::int16_t>(
                        c.temp - (d >> 8) - (static_cast<int>(r & 255U) < (d & 255) ? 1 : 0));
                }
            }
            if (change_state(w, c, i)) continue;
            if (what == Kind::Solid) { step_solid(w, i); continue; }
            if (react(w, i)) continue;
            // It may have turned into something else on the spot.
            const Element &e = elements[c.type];
            if (e.kind == Kind::None || e.kind == Kind::Solid) continue;
            if (e.wind != 0 && carried(w, i, x, y, e.wind)) continue;
            if (e.kind == Kind::Powder) step_powder(w, i);
            else if (e.kind == Kind::Liquid) step_liquid(w, i);
            else step_gas(w, i);
        }
    }
    w.grains = grains;
    step_heat(w);
    step_air(w);
    step_flyers(w);
    step_blasts(w);
    if (w.hurt_in > 0)
    {
        // Soon after the blast, and again once the dust has settled.
        --w.hurt_in;
        if (w.hurt_in == 55 || w.hurt_in == 30 || w.hurt_in == 0) collapse(w);
    }
    if (w.bolt.life > 0) --w.bolt.life;
}

void explode(World &w, int cx, int cy, float energy) noexcept
{
    if (energy > 46.0F) energy = 46.0F;
    {
        const int r = static_cast<int>(energy);
        if (w.hurt_in == 0) { w.hurt_x0 = cx - r; w.hurt_x1 = cx + r; w.hurt_y0 = cy - r; w.hurt_y1 = cy + r; }
        else
        {
            if (cx - r < w.hurt_x0) w.hurt_x0 = cx - r;
            if (cx + r > w.hurt_x1) w.hurt_x1 = cx + r;
            if (cy - r < w.hurt_y0) w.hurt_y0 = cy - r;
            if (cy + r > w.hurt_y1) w.hurt_y1 = cy + r;
        }
        w.hurt_in = 60;
    }
    const int rays = static_cast<int>(energy * 9.0F);
    for (int k = 0; k < rays; ++k)
    {
        const float a = (static_cast<float>(k) + unit(w)) * 6.2832F / static_cast<float>(rays);
        const float dx = std::cos(a), dy = std::sin(a);
        float left = energy * (0.8F + 0.4F * unit(w));
        float x = static_cast<float>(cx) + 0.5F, y = static_cast<float>(cy) + 0.5F;
        while (left > 0.0F)
        {
            const int ix = static_cast<int>(std::floor(x)), iy = static_cast<int>(std::floor(y));
            if (!inside(ix, iy)) break;
            const int i = at(ix, iy);
            Cell &c = w.cells[i];
            const float force = left / energy;
            float cost = 1.0F;
            const Kind what = kind(c);
            if (c.type == Wall || c.type == Void || c.type == Cloner) break;
            if (c.type == C4 || c.type == Nitro)
                { if (c.life <= 0) c.life = static_cast<std::int16_t>(1 + (rnd(w) >> 30)); cost = 0.6F; }
            else if (burns(c.type) && what != Kind::Solid && c.type != Thermite) ignite(w, i);
            else if (what == Kind::None) { if (odds(w, static_cast<unsigned>(force * 26000.0F))) { c = make(w, Fire); c.life = static_cast<std::int16_t>(8 + (rnd(w) >> 28)); } }
            else if (what == Kind::Gas) { }
            else
            {
                cost = c.type == Metal ? 5.0F : c.type == Stone || c.type == Battery ? 3.4F
                       : what == Kind::Solid ? 2.2F : 1.5F;
                if (left < cost * 1.5F)
                {
                    c.temp = static_cast<std::int16_t>(c.temp + (c.temp < 600 ? 60 : 0));
                    break; // scorched, but it holds
                }
                Flyer f{};
                f.cell = c;
                if (c.type == Wood) f.cell = make(w, odds(w, 30000) ? Ash : Fire);
                else if (what == Kind::Solid) f.cell = make(w, rubble(c.type));
                f.x = x;
                f.y = y;
                const float v = (1.2F + 4.8F * force) * (0.5F + unit(w));
                f.vx = dx * v + both(w) * 0.6F;
                f.vy = dy * v - 0.9F + both(w) * 0.6F;
                f.what = Flyer::Debris;
                const Element &e = elements[f.cell.type];
                f.r = e.r; f.g = e.g; f.b = e.b;
                // Too many to fly: leave the grain where it is.
                if (w.flyer_count < flyer_max)
                {
                    if (e.kind != Kind::Gas) add_flyer(w, f);
                    c = odds(w, 20000) ? make(w, Fire) : Cell{};
                }
                else if (what == Kind::Solid) c = f.cell;
            }
            left -= cost;
            x += dx;
            y += dy;
        }
    }
    for (int k = 0; k < static_cast<int>(energy); ++k)
    {
        Flyer s{};
        const float a = unit(w) * 6.2832F, v = energy * 0.16F * (0.3F + unit(w));
        s.x = static_cast<float>(cx);
        s.y = static_cast<float>(cy);
        s.vx = std::cos(a) * v;
        s.vy = std::sin(a) * v - 0.8F;
        s.life = static_cast<std::int16_t>(18 + (rnd(w) >> 27));
        s.what = Flyer::Spark;
        s.r = 255; s.g = 190; s.b = 90;
        add_flyer(w, s);
    }
    w.pressure[air_xy(cx, cy)] += energy * 1.6F;
    const float loud = energy / 46.0F;
    w.events.booms++;
    if (loud > w.events.boom)
    {
        w.events.boom = loud;
        w.events.boom_x = static_cast<float>(cx) / (W / 2.0F) - 1.0F;
    }
}

void lightning(World &w, int x, int y) noexcept
{
    x = x < 0 ? 0 : x >= W ? W - 1 : x;
    y = y < 0 ? 0 : y >= H ? H - 1 : y;
    int hit = y;
    while (hit < H && open(w.cells[at(x, hit)])) ++hit;
    Bolt &b = w.bolt;
    b.count = Bolt::points;
    b.life = 14;
    float sway = 0.0F;
    for (int k = 0; k < b.count; ++k)
    {
        const float f = static_cast<float>(k) / static_cast<float>(b.count - 1);
        sway = sway * 0.8F + both(w) * 7.0F;
        b.x[k] = static_cast<float>(x) + sway * (1.0F - f * f * f);
        b.y[k] = f * static_cast<float>(hit);
        const int ix = static_cast<int>(b.x[k]), iy = static_cast<int>(b.y[k]);
        if (inside(ix, iy) && burns(w.cells[at(ix, iy)].type)) ignite(w, at(ix, iy));
    }
    b.x[b.count - 1] = static_cast<float>(x);
    w.events.zaps++;
    if (hit >= H) return;
    for (int dy = -3; dy <= 3; ++dy)
        for (int dx = -3; dx <= 3; ++dx)
        {
            if (!inside(x + dx, hit + dy)) continue;
            const int i = at(x + dx, hit + dy);
            Cell &c = w.cells[i];
            if (c.type == Metal) { if (c.life == 0) c.life = 7; }
            else if (c.type == Sand) become(w, c, Glass);
            else if (burns(c.type)) ignite(w, i);
            else if (c.type == Empty) c = make(w, Fire);
        }
    if (w.cells[at(x, hit)].type != Metal) explode(w, x, hit > 0 ? hit - 1 : 0, 7.0F);
}

void paint(World &w, int cx, int cy, int radius, int type, float density, bool square) noexcept
{
    if (type == ToolLightning) return;
    const bool tool = type >= ToolHeat;
    const bool erase = type == ToolErase || type == Empty;
    const bool loose = !tool && !erase && elements[type].kind != Kind::Solid;
    const auto chance = static_cast<unsigned>((density < 0.02F ? 0.02F : density) * 65536.0F);
    const int limit = radius * radius + radius;
    for (int dy = -radius; dy <= radius; ++dy)
        for (int dx = -radius; dx <= radius; ++dx)
        {
            if ((!square && dx * dx + dy * dy > limit) || !inside(cx + dx, cy + dy)) continue;
            Cell &c = w.cells[at(cx + dx, cy + dy)];
            if (erase) { c = Cell{}; continue; }
            if (tool)
            {
                if (c.type == Empty || c.type == Wall) continue;
                const int t = c.temp + (type == ToolHeat ? 45 : -25);
                c.temp = static_cast<std::int16_t>(t > 3000 ? 3000 : t < -250 ? -250 : t);
                continue;
            }
            // Drawing goes into free space; a cloner instead takes on what is drawn on it.
            if (c.type == Cloner && type != Cloner && type != Wall && type != Void) { c.life = static_cast<std::int16_t>(type); continue; }
            if (type == Fire && burns(c.type)) { ignite(w, at(cx + dx, cy + dy)); continue; }
            if (!open(c) && !(elements[type].kind == Kind::Solid && kind(c) != Kind::Solid)) continue;
            if (loose && (rnd(w) >> 16) >= chance) continue;
            c = make(w, type);
        }
}

void blow(World &w, float x, float y, int radius, float vx, float vy) noexcept
{
    const int ax = static_cast<int>(x) / AB, ay = static_cast<int>(y) / AB, r = radius / AB + 2;
    for (int dy = -r; dy <= r; ++dy)
        for (int dx = -r; dx <= r; ++dx)
        {
            const int bx = ax + dx, by = ay + dy;
            if (dx * dx + dy * dy > r * r || bx < 0 || by < 0 || bx >= W / AB || by >= H / AB) continue;
            const int a = (by + 1) * AS + bx + 1;
            w.vx[a] += (vx - w.vx[a]) * 0.35F;
            w.vy[a] += (vy - w.vy[a]) * 0.35F;
        }
}

void sanitise(World &w) noexcept
{
    for (int y = 0; y < H; ++y)
        for (int x = 0; x < W; ++x)
        {
            Cell &c = w.cells[at(x, y)];
            if (c.type >= TypeCount) c = Cell{};
            if (c.type == Cloner && (c.life < 0 || c.life >= TypeCount)) c.life = 0;
            if (c.temp > 3000) c.temp = 3000;
            if (c.temp < -273) c.temp = -273;
        }
}

namespace
{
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

void load_scene(World &w, int scene) noexcept
{
    clear(w);
    switch (scene)
    {
    case 0: garden(w); break;
    case 1: volcano(w); break;
    case 2: hourglass(w); break;
    case 3: demolition(w); break;
    case 4: fireworks(w); break;
    case 5: power_plant(w); break;
    default: break;
    }
}
} // namespace grain
