// Grainfall - the picture of the world.
// SPDX-License-Identifier: GPL-3.0-or-later
#include "view.hpp"
#include "jobs.hpp"

#include <cstring>

namespace grain
{
namespace
{
inline int clip(int v) noexcept { return v < 0 ? 0 : v > 255 ? 255 : v; }

struct Light { int r, g, b; };

inline void plot(View &v, int x, int y, int r, int g, int b, int light) noexcept
{
    if (!inside(x, y)) return;
    v.image[y * W + x] = pack(clip(r), clip(g), clip(b));
    int *e = v.emit[y / AB + 1][x / AB + 1];
    e[0] += r * light; e[1] += g * light; e[2] += b * light;
}

void blur(View &v) noexcept
{
    // emit -> glow: three rounds of a small box blur each way, then a slow fade.
    static int a[AH][AS][3], b[AH][AS][3];
    std::memcpy(a, v.emit, sizeof a);
    for (int round = 0; round < 3; ++round)
    {
        for (int y = 0; y < AH; ++y)
            for (int x = 0; x < AS; ++x)
                for (int c = 0; c < 3; ++c)
                {
                    int sum = 0;
                    for (int k = -2; k <= 2; ++k)
                    {
                        const int t = x + k;
                        if (t >= 0 && t < AS) sum += a[y][t][c];
                    }
                    b[y][x][c] = sum;
                }
        for (int y = 0; y < AH; ++y)
            for (int x = 0; x < AS; ++x)
                for (int c = 0; c < 3; ++c)
                {
                    int sum = 0;
                    for (int k = -2; k <= 2; ++k)
                    {
                        const int t = y + k;
                        if (t >= 0 && t < AH) sum += b[t][x][c];
                    }
                    a[y][x][c] = sum / 25;
                }
    }
    for (int y = 0; y < AH; ++y)
        for (int x = 0; x < AS; ++x)
            for (int c = 0; c < 3; ++c)
            {
                int now = a[y][x][c] >> 4;
                if (now > 200) now = 200 + (now - 200) / 6;
                if (now > 330) now = 330;
                v.glow[y][x][c] = (v.glow[y][x][c] * 3 + now) >> 2;
            }
}

void shade_rows(View &v, const World &w, int from, int to) noexcept;
struct ShadeJob { View *v; const World *w; };
struct EnlargeJob { const View *v; std::uint32_t *screen; int sx, sy; };
void enlarge_rows(const View &v, std::uint32_t *screen, int sx, int sy, int first, int last) noexcept;
} // namespace

Rgb item_colour(int item) noexcept
{
    if (item >= ToolHeat) { const Tool &t = tools[item - ToolHeat]; return {t.r, t.g, t.b}; }
    const Element &e = elements[item];
    return {e.r, e.g, e.b};
}

namespace
{
// Whole air blocks per part (from and to are multiples of 4), so no two threads add
// light to the same place.
void shade_rows(View &v, const World &w, int from, int to) noexcept
{
    const auto tick = w.tick;
    int line[AS][3];
    for (int y = from; y < to; ++y)
    {
        // Light between the blocks' centres, first down the rows, then along them.
        const int gy = (y + AB / 2) / AB, fy = ((y + AB / 2) % AB) * 2 + 1;
        for (int x = 0; x < AS; ++x)
            for (int c = 0; c < 3; ++c)
                line[x][c] = v.glow[gy][x][c] * (8 - fy) + v.glow[gy + 1][x][c] * fy;
        const int sky_r = 10 + y * 12 / H, sky_g = 12 + y * 13 / H, sky_b = 24 + y * 18 / H;
        const Cell *row = &w.cells[at(0, y)];
        std::uint32_t *out = &v.image[y * W];
        for (int x = 0; x < W; ++x)
        {
            const Cell &c = row[x];
            const int gx = (x + AB / 2) / AB, fx = ((x + AB / 2) % AB) * 2 + 1;
            const int lr = (line[gx][0] * (8 - fx) + line[gx + 1][0] * fx) >> 6;
            const int lg = (line[gx][1] * (8 - fx) + line[gx + 1][1] * fx) >> 6;
            const int lb = (line[gx][2] * (8 - fx) + line[gx + 1][2] * fx) >> 6;
            if (c.type == Empty)
            {
                out[x] = pack(clip(sky_r + (lr >> 1)), clip(sky_g + (lg >> 1)), clip(sky_b + (lb >> 1)));
                continue;
            }
            const Element &e = elements[c.type];
            int r = e.r, g = e.g, b = e.b;
            int light = 0; // light given off, in 16ths of the colour
            const int grit = static_cast<int>(c.shade) - 128;
            switch (c.type)
            {
            case Fire:
            {
                const int t = c.life > 50 ? 50 : c.life;
                r = 255; g = 60 + t * 3 + (grit >> 3); b = 14 + t * 3 / 2;
                if (c.temp > 1800) { b = 220; g = 240; }
                if (t < 10) { r = 150 + t * 10; g = g * (t + 5) / 15; }
                light = 14;
                break;
            }
            case Smoke: case Steam: case Methane:
            {
                int a = c.type == Smoke ? (c.life > 150 ? 150 : c.life) : c.type == Steam ? 90 : 70;
                a = a * (180 + (grit >> 1)) / 256;
                r = sky_r + (r - sky_r) * a / 256; g = sky_g + (g - sky_g) * a / 256; b = sky_b + (b - sky_b) * a / 256;
                break;
            }
            case Water: case SaltWater: case Acid: case Nitro: case LiquidN2: case Oil:
            {
                const Cell &up = row[x - S];
                if (up.type == Empty || elements[up.type].kind == Kind::Gas) { r += 60; g += 60; b += 40; }
                else
                {
                    // A slow shimmer that belongs to the place, not to the grain.
                    const int s = static_cast<int>((static_cast<unsigned>(x) * 5U + static_cast<unsigned>(y) * 11U + tick) >> 3 & 15U);
                    const int f = (s < 8 ? s : 15 - s) - 3;
                    r += f; g += f * 2; b += f * 2;
                }
                if (c.type == Acid) light = 2;
                if (c.type == Nitro && c.life > 0) { r = g = b = 255; light = 12; }
                break;
            }
            case Lava: case MoltenGlass: case MoltenMetal:
            {
                const int s = static_cast<int>((static_cast<unsigned>(x) * 7U + static_cast<unsigned>(y) * 13U + tick / 2) >> 3 & 31U);
                g += (s < 16 ? s : 31 - s) * 3 + (grit >> 3);
                b += grit >> 4;
                light = 10;
                break;
            }
            case Wall:
                { const int k = ((x >> 3) + (y >> 3)) & 1 ? 5 : -5; r += k; g += k; b += k; break; }
            case Metal:
                if (c.life >= 6) { r = 190; g = 230; b = 255; light = 14; }
                else { const int k = ((x + y) & 7) == 0 ? 14 : (grit >> 5); r += k; g += k; b += k; }
                break;
            case Glass:
                r = (r + sky_r) / 2; g = (g + sky_g) / 2; b = (b + sky_b) / 2;
                if (((x - y) & 15) < 2) { r += 50; g += 50; b += 50; }
                break;
            case Ice:
                if (((x + 2 * y) & 31) < 3) { r += 36; g += 28; }
                r += grit >> 4; g += grit >> 4;
                break;
            case Wood:
            {
                const int k = ((x * 3 + (y >> 3)) & 7) < 2 ? -18 : (grit >> 5);
                r += k; g += k; b += k;
                break;
            }
            case Flower:
                if (c.vel == 255) { r = 255; g = 236; b = 130; }
                else
                {
                    constexpr std::uint8_t petals[6][3] = {{246, 112, 168}, {250, 226, 90}, {240, 240, 250}, {188, 110, 240}, {250, 120, 70}, {110, 160, 250}};
                    const std::uint8_t *p = petals[(c.vel >> 1) % 6];
                    r = p[0] + (grit >> 3); g = p[1] + (grit >> 3); b = p[2] + (grit >> 3);
                }
                break;
            case Battery: { const int k = (y & 7) < 2 ? 40 : 0; r += k; g += k; b += k; if ((tick & 63U) < 6) light = 6; break; }
            case Cloner: { const int k = static_cast<int>((static_cast<unsigned>(x + y) + tick / 4) & 7U) < 3 ? 26 : -20; r += k; g += k; light = 1; break; }
            case Void: { const int k = static_cast<int>((static_cast<unsigned>(x - y) + tick / 4) & 7U) < 2 ? 40 : 0; r += k; b += k; break; }
            default: { const int k = grit * (r + g + b + 90) / 3200; r += k; g += k; b += k; break; }
            }
            if (c.life > 0 && (c.type == Wood || c.type == Coal || c.type == Plant || c.type == Fuse || c.type == Thermite || c.type == Seed || c.type == Flower))
            {
                // Alight: embers that flicker.
                const int f = static_cast<int>((static_cast<unsigned>(c.shade) * 3U + tick * 5U) & 127U);
                r = 200 + f / 3; g = 60 + f; b = 20 + f / 4;
                if (c.type == Thermite) { r = 255; g = 245; b = 220; }
                light = c.type == Thermite ? 24 : 7;
            }
            else if (c.temp > 480 && light == 0 && e.kind != Kind::Gas)
            {
                int h = (c.temp - 480) / 4;
                if (h > 230) h = 230;
                r += h; g += h * h / 420; b += h * h / 1400;
                light = h >> 5;
            }
            if (light != 0)
            {
                int *m = v.emit[y / AB + 1][x / AB + 1];
                m[0] += r * light; m[1] += g * light; m[2] += b * light;
                r += lr >> 3; g += lg >> 3; b += lb >> 3;
            }
            else
            {
                r += lr * (r + 50) >> 9; g += lg * (g + 50) >> 9; b += lb * (b + 50) >> 9;
            }
            out[x] = pack(clip(r), clip(g), clip(b));
        }
    }
}
} // namespace

void shade(View &v, const World &w) noexcept
{
    std::memset(v.emit, 0, sizeof v.emit);
    ShadeJob job{&v, &w};
    jobs::run([](void *context, int part) noexcept {
        const auto &j = *static_cast<ShadeJob *>(context);
        shade_rows(*j.v, *j.w, H / jobs::parts * part, H / jobs::parts * (part + 1));
    }, &job);
    for (int k = 0; k < w.flyer_count; ++k)
    {
        const Flyer &f = w.flyers[k];
        const int x = static_cast<int>(f.x), y = static_cast<int>(f.y);
        if (f.what == Flyer::Debris) { plot(v, x, y, f.r, f.g, f.b, 0); continue; }
        const int a = f.life > 24 ? 256 : 40 + f.life * 9;
        const int r = f.r * a / 256, g = f.g * a / 256, b = f.b * a / 256;
        plot(v, x, y, r, g, b, 22);
        const int tx = static_cast<int>(f.x - f.vx * 0.6F), ty = static_cast<int>(f.y - f.vy * 0.6F);
        if (tx != x || ty != y) plot(v, tx, ty, r * 5 / 8, g * 5 / 8, b * 5 / 8, 6);
    }
    if (w.bolt.life > 0)
        for (int k = 1; k < w.bolt.count; ++k)
            for (int s = 0; s < 12; ++s)
            {
                const float t = static_cast<float>(s) / 12.0F;
                const int x = static_cast<int>(w.bolt.x[k - 1] + (w.bolt.x[k] - w.bolt.x[k - 1]) * t);
                const int y = static_cast<int>(w.bolt.y[k - 1] + (w.bolt.y[k] - w.bolt.y[k - 1]) * t);
                const int p = 40 + w.bolt.life * 15;
                plot(v, x, y, p, p, 255, w.bolt.life * 2);
                plot(v, x + 1, y, p * 3 / 4, p * 3 / 4, 230, 0);
            }
    blur(v);
}

void enlarge(const View &v, std::uint32_t *screen, int sx, int sy) noexcept
{
    EnlargeJob job{&v, screen, sx, sy};
    jobs::run([](void *context, int part) noexcept {
        const auto &j = *static_cast<EnlargeJob *>(context);
        constexpr int rows = H * 3 / jobs::parts;
        enlarge_rows(*j.v, j.screen, j.sx, j.sy, rows * part, rows * (part + 1));
    }, &job);
}

namespace
{
void enlarge_rows(const View &v, std::uint32_t *screen, int sx, int sy, int first, int last) noexcept
{
    std::uint32_t wide[screen_w + 64];
    int have = -1;
    for (int y = first; y < last; ++y)
    {
        int from = y + sy;
        from = from < 0 ? 0 : from >= H * 3 ? H * 3 - 1 : from;
        from /= 3;
        if (from != have)
        {
            have = from;
            const std::uint32_t *in = &v.image[from * W];
            std::uint32_t *o = wide + 32;
            for (int x = 0; x < W; ++x, o += 3) o[0] = o[1] = o[2] = in[x];
            for (int k = 0; k < 32; ++k) { wide[k] = in[0]; o[k] = in[W - 1]; }
        }
        std::memcpy(screen + y * screen_w, wide + 32 + sx, screen_w * sizeof(std::uint32_t));
    }
}
} // namespace
} // namespace grain
