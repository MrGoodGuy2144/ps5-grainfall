// Grainfall - maps: demolition, explosives, electricity, challenges.
// SPDX-License-Identifier: GPL-3.0-or-later
#include "maps_pen.hpp"

namespace grain::maps
{
namespace
{
void ground(Pen &p, int y) noexcept { p.box(0, y, W, H, Stone); p.box(0, y - 6, W, y, Dirt); }
// The main fuse runs deep in the rock, where the blasts don't cut it. Its end is on the left.
// Wall over it, with holes for the risers: draw those first.
void main_fuse(Pen &p, int up, int right) noexcept
{
    p.box(12, 315, right, 318, Fuse);
    p.box(12, up - 14, 15, 318, Fuse);
    for (int x = 15; x < right + 6; ++x) if (p.type(x, 313) != Fuse) p.box(x, 311, x + 1, 315, Wall);
}
void riser(Pen &p, int x, int y) noexcept { p.box(x, y, x + 3, 316, Fuse); }
void barrel(Pen &p, int x, int y, int t) noexcept // 26 x 30, standing on y
{
    p.frame(x, y - 30, x + 26, y, 3, Wood);
    p.box(x + 3, y - 27, x + 23, y - 3, t);
}
void pylon(Pen &p, int x, int y, int h) noexcept
{
    p.line(x - 12, y, x, y - h, 1, Stone); p.line(x + 12, y, x, y - h, 1, Stone);
    p.box(x - 16, y - h + 8, x + 17, y - h + 11, Stone);
}
void rocket_tube(Pen &p, int x, int y, int h) noexcept
{
    p.box(x, y - 26, x + 3, y, Metal); p.box(x + 15, y - 26, x + 18, y, Metal); p.box(x + 3, y - h, x + 15, y, Firework);
}
// Five-by-seven letters of metal.
void letters(Pen &p, int x, int y, int size, const char *s) noexcept
{
    static constexpr struct { char c; unsigned char row[7]; } font[] = {
        {'A', {14, 17, 17, 31, 17, 17, 17}}, {'B', {30, 17, 17, 30, 17, 17, 30}}, {'E', {31, 16, 16, 30, 16, 16, 31}},
        {'G', {14, 17, 16, 23, 17, 17, 14}}, {'I', {31, 4, 4, 4, 4, 4, 31}}, {'N', {17, 25, 21, 19, 17, 17, 17}},
        {'O', {14, 17, 17, 17, 17, 17, 14}}, {'P', {30, 17, 17, 30, 16, 16, 16}}, {'R', {30, 17, 17, 30, 20, 18, 17}}};
    for (; *s != 0; ++s, x += size * 6)
        for (const auto &f : font)
            if (f.c == *s)
                for (int b = 0; b < 7; ++b)
                    for (int a = 0; a < 5; ++a)
                        if (f.row[b] >> (4 - a) & 1) p.box(x + a * size, y + b * size, x + (a + 1) * size, y + (b + 1) * size, Metal);
}
} // namespace

void wrecking(Pen &p, int k) noexcept
{
    switch (k)
    {
    case 1: // Skyscraper
        ground(p, 292); p.block(230, 286, 180, 14, Stone);
        for (int x = 250; x < 400; x += 32) { p.box(x, 272, x + 16, 283, C4); riser(p, x + 8, 283); }
        p.box(316, 4, 320, 34, Metal);
        p.block(40, 286, 60, 5, Stone); p.block(540, 286, 72, 6, Stone); main_fuse(p, 286, 400);
        break;
    case 2: // Bridge
        p.box(0, 306, W, H, Stone); p.box(0, 160, 90, H, Stone); p.box(550, 160, W, H, Stone); p.pour(90, 262, 550, 306, Water);
        p.box(90, 160, 550, 168, Stone);
        for (int q = 0; q < 4; ++q)
        {
            const int x = 160 + q * 100;
            p.box(x, 168, x + 18, 306, Stone); p.box(x + 1, 226, x + 17, 240, C4); riser(p, x + 8, 240);
            p.line(x + 9, 120, x + 9, 160, 1, Metal); p.line(x + 9, 122, x - 40, 160, 1, Metal); p.line(x + 9, 122, x + 58, 160, 1, Metal);
        }
        for (int q = 0; q < 4; ++q) { p.box(120 + q * 110, 148, 150 + q * 110, 158, Wood); }
        for (const int x : {92, 536}) { p.box(x, 168, x + 12, 182, C4); riser(p, x + 5, 182); }
        main_fuse(p, 160, 543);
        break;
    case 3: // Dam break
        p.box(0, 300, W, H, Stone); p.pour(0, 100, 250, 300, Water);
        for (int y = 84; y < 300; ++y) p.box(250, y, 274 + (y - 84) / 5, y + 1, Stone);
        p.box(256, 256, 304, 292, C4); p.box(270, 70, 272, 256, Fuse); p.box(270, 70, 300, 72, Fuse);
        for (int q = 0; q < 4; ++q) p.house(400 + q * 58, 300, 46, 34, Wood, Wood);
        break;
    case 4: // Chimneys
        ground(p, 292);
        for (int q = 0; q < 5; ++q)
        {
            const int x = 80 + q * 116, h = 210 - q * 18;
            for (int y = 286 - h; y < 286; ++y) { const int a = 13 + (y - 286 + h) / 18; p.box(x - a, y, x - a + 6, y + 1, Stone); p.box(x + a - 6, y, x + a, y + 1, Stone); }
            p.box(x - 16, 286 - h, x + 16, 290 - h, Metal); p.box(x - 8, 292 - h, x + 8, 294 - h, Empty);
            p.box(x - 17, 266, x + 17, 286, C4); riser(p, x, 286);
        }
        main_fuse(p, 286, 548);
        break;
    case 5: // Castle siege
        ground(p, 286);
        for (const int x : {190, 300, 430, 540}) { p.box(x, 140, x + 44, 280, Stone); p.box(x + 10, 156, x + 34, 262, Empty); for (int a = x; a < x + 44; a += 16) p.box(a, 132, a + 10, 140, Stone); }
        p.box(234, 196, 300, 280, Stone); p.box(474, 196, 540, 280, Stone); p.box(344, 170, 430, 280, Stone); p.box(354, 182, 420, 280, Empty); p.box(370, 240, 404, 280, Wood);
        for (const int x : {190, 300, 430, 540}) { p.box(x - 2, 284, x + 46, 304, Gunpowder); riser(p, x + 20, 304); }
        for (const int x : {244, 484}) { p.box(x, 270, x + 46, 280, C4); riser(p, x + 20, 280); }
        main_fuse(p, 280, 564); p.line(70, 278, 130, 240, 3, Wood); p.disc(76, 270, 10, 10, Wood); p.disc(110, 270, 10, 10, Wood);
        break;
    case 6: // Bank vault
        p.box(0, 280, W, H, Stone); p.box(100, 90, 540, 280, Stone); p.box(112, 104, 528, 280, Empty); p.roof(320, 40, 240, 50, Stone);
        for (int x = 136; x < 520; x += 40) if (x < 200 || x > 430) p.box(x, 104, x + 8, 280, Stone);
        p.frame(220, 150, 420, 280, 16, Metal); p.frame(236, 166, 404, 264, 8, Stone); p.pour(250, 210, 390, 256, Salt);
        p.box(204, 250, 220, 280, C4); p.box(420, 250, 436, 280, C4); p.box(300, 138, 340, 150, C4);
        p.box(210, 244, 212, 250, Fuse); p.box(190, 244, 212, 246, Fuse); p.box(188, 120, 190, 246, Fuse); p.box(188, 128, 452, 130, Fuse); p.box(450, 128, 452, 262, Fuse); p.box(436, 260, 452, 262, Fuse); p.box(319, 130, 321, 138, Fuse);
        p.box(114, 120, 190, 122, Fuse);
        break;
    case 7: // Water tower
        ground(p, 292);
        for (int q = 0; q < 2; ++q)
        {
            const int x = 130 + q * 270;
            p.tank(x, 60, x + 130, 150, 6, Metal); p.box(x + 6, 72, x + 124, 144, Water); p.roof(x + 65, 32, 74, 28, Metal);
            for (int a = x + 8; a < x + 130; a += 38) { p.box(a, 150, a + 6, 286, Metal); p.box(a - 6, 264, a + 12, 286, C4); riser(p, a + 2, 286); }
            p.box(x + 8, 206, x + 128, 210, Metal);
        }
        p.house(286, 286, 70, 44, Wood, Wood); p.house(560, 286, 66, 40, Wood, Wood); main_fuse(p, 286, 530);
        break;
    case 8: // Stadium
        ground(p, 292);
        for (int q = 0; q < 8; ++q)
        {
            const int y = 270 - q * 20;
            p.box(190 - q * 20, y, 212 - q * 20, 286, Stone); p.box(428 + q * 20, y, 450 + q * 20, 286, Stone);
            if (q % 2 == 0) { p.box(192 - q * 20, 274, 208 - q * 20, 286, C4); riser(p, 200 - q * 20, 286); p.box(432 + q * 20, 274, 448 + q * 20, 286, C4); riser(p, 440 + q * 20, 286); }
        }
        for (const int x : {42, 594}) { p.box(x, 60, x + 6, 286, Metal); p.box(x - 5, 266, x + 11, 286, C4); riser(p, x + 2, 286); }
        p.line(42, 62, 170, 84, 2, Metal); p.line(598, 62, 470, 84, 2, Metal);
        p.box(214, 262, 217, 286, Wood); p.box(424, 262, 427, 286, Wood); main_fuse(p, 286, 600);
        break;
    case 9: // Launch pad
        ground(p, 292); p.box(230, 276, 410, 292, Stone); p.box(296, 276, 344, 288, Empty);
        p.box(290, 90, 350, 270, Metal); p.box(296, 96, 344, 176, Methane); p.box(296, 182, 344, 262, Nitro); p.roof(320, 40, 30, 50, Metal);
        p.roof(284, 220, 14, 50, Metal); p.roof(356, 220, 14, 50, Metal); p.box(300, 270, 340, 276, Metal);
        p.box(312, 262, 328, 270, C4); p.box(319, 270, 321, 288, Fuse); p.box(140, 288, 321, 290, Fuse); p.box(140, 262, 142, 290, Fuse);
        p.box(400, 70, 406, 276, Metal); p.box(430, 70, 436, 286, Metal); for (int y = 80; y < 270; y += 24) p.line(403, y, 433, y + 20, 1, Metal);
        for (int y = 100; y < 260; y += 70) p.box(350, y, 400, y + 3, Metal);
        p.block(40, 286, 60, 2, Stone); p.block(530, 286, 72, 3, Stone);
        break;
    default: // Old factory
        ground(p, 292);
        for (int q = 0; q < 3; ++q)
        {
            const int x = 60 + q * 110;
            p.frame(x, 200, x + 110, 286, 6, Stone); p.line(x, 200, x + 100, 164, 2, Metal); p.box(x + 100, 162, x + 104, 200, Glass);
            p.box(x + 20, 256, x + 50, 280, Metal); p.box(x + 64, 268, x + 90, 280, C4); riser(p, x + 76, 280);
        }
        for (const int x : {420, 470}) { p.box(x, 80, x + 6, 286, Stone); p.box(x + 22, 80, x + 28, 286, Stone); p.box(x + 6, 266, x + 22, 286, C4); riser(p, x + 14, 286); }
        for (const int x : {520, 578}) { p.tank(x, 220, x + 48, 286, 4, Metal); p.box(x + 4, 230, x + 44, 282, Oil); }
        p.box(560, 280, 586, 286, C4); riser(p, 572, 286); main_fuse(p, 286, 574);
        break;
    }
}

void bangs(Pen &p, int k) noexcept
{
    switch (k)
    {
    case 1: // Powder kegs
        p.box(0, 0, W, H, Stone); p.box(40, 110, 600, 280, Empty); p.roof(320, 70, 280, 40, Empty);
        for (int x = 70; x < 570; x += 32) barrel(p, x, 280, Gunpowder);
        for (int x = 118; x < 520; x += 32) barrel(p, x, 250, Gunpowder);
        for (int x = 182; x < 450; x += 32) barrel(p, x, 220, Gunpowder);
        p.box(290, 0, 350, 80, Empty);
        break;
    case 2: // Fuse maze
        p.box(0, 0, W, H, Stone);
        for (int q = 0; q < 6; ++q)
        {
            const int y = 40 + q * 48;
            p.box(30, y, 610, y + 2, Fuse);
            if (q < 5) { const int x = q & 1 ? 32 + p.r(80) : 520 + p.r(80); p.box(x, y, x + 2, y + 50, Fuse); }
            for (int a = 0; a < 4; ++a) { const int x = 90 + a * 140 + p.r(60), up = p.r(2) ? 1 : -1; if (q == 0 && up < 0) continue; p.box(x, up > 0 ? y : y - 14, x + 2, up > 0 ? y + 16 : y, Fuse); if (up > 0) p.disc(x + 1, y + 20, 10, 7, a & 1 ? C4 : Gunpowder); else p.disc(x + 1, y - 18, 10, 7, Gunpowder); }
        }
        p.box(0, 0, 60, 30, Empty); p.box(30, 20, 32, 42, Fuse);
        break;
    case 3: // Nitro lake
        p.box(0, 300, W, H, Stone); p.slope(0, 170, 150, 300, Stone); p.box(490, 170, W, H, Stone);
        for (int x = 0; x < 150; ++x) p.box(x, p.top(x) - 5, x + 1, p.top(x), Sand);
        p.pour(100, 250, 490, 300, Nitro);
        p.box(150, 160, 490, 165, Wood); for (int x = 200; x < 480; x += 60) p.box(x, 165, x + 4, 300, Wood);
        p.house(520, 170, 80, 50, Stone, Wood);
        break;
    case 4: // Minefield
        p.box(0, 290, W, H, Stone); p.box(0, 250, W, 290, Dirt);
        for (int x = 40; x < 620; x += 34 + p.r(16)) { const int y = 254 + p.r(14); p.box(x - 7, y, x + 8, y + 7, C4); p.box(x - 1, 247, x + 2, y, C4); }
        for (const int x : {20, 616}) p.box(x, 210, x + 4, 250, Wood);
        p.line(20, 220, 60, 220, 1, Wood); p.block(300, 250, 60, 3, Stone);
        break;
    case 5: // Chain reaction
        p.box(0, 306, W, H, Stone);
        for (int q = 0; q < 9; ++q)
        {
            const int x = 40 + q * 66, y = 270 - q * 24;
            p.box(x, y, x + 60, y + 8, Wall); p.box(x + 16, y - 14, x + 44, y, C4);
            p.box(x + 44, y - 2, x + 62, y, Fuse); p.box(x + 60, y - 34, x + 62, y, Fuse); p.box(x + 60, y - 36, x + 84, y - 34, Fuse);
        }
        p.box(20, 268, 56, 270, Fuse); p.box(20, 250, 22, 270, Fuse);
        break;
    case 6: // Checkerboard
        p.box(0, 306, W, H, Stone);
        for (int b = 0; b < 8; ++b) for (int a = 0; a < 12; ++a) p.box(140 + a * 30, 66 + b * 30, 170 + a * 30, 96 + b * 30, (a + b) & 1 ? C4 : Stone);
        break;
    case 7: // Gas cavern
        p.box(0, 90, W, H, Stone); p.box(0, 84, W, 90, Dirt);
        for (int q = 0; q < 5; ++q) p.disc(90 + q * 115, 200 + p.r(40), 60, 40, Methane);
        p.line(90, 210, 550, 220, 5, Methane);
        p.box(314, 84, 326, 170, Methane); p.box(306, 76, 334, 90, Metal);
        p.block(90, 84, 72, 2, Stone); p.house(440, 84, 90, 40, Wood, Wood); p.tree(590, 50);
        break;
    case 8: // Thermite tower
        p.box(0, 300, W, H, Stone);
        for (int q = 0; q < 7; ++q)
        {
            const int y = 60 + q * 34; p.box(220, y + 31, 420, y + 34, Metal); p.box(220, y, 226, y + 34, Stone); p.box(414, y, 420, y + 34, Stone);
            if (q) p.pour(250 + (q & 1) * 80, y + 14, 310 + (q & 1) * 80, y + 31, q == 6 ? Gunpowder : q % 3 == 0 ? Coal : Sand);
        }
        p.pour(230, 48, 410, 91, Thermite); p.box(319, 24, 321, 60, Fuse);
        break;
    case 9: // Grand finale
        p.box(0, 306, W, H, Stone);
        for (int r = 0; r < 3; ++r)
        {
            const int y = 304 - r * 62; // rows lit in turn: a long fuse runs back along each
            if (r) p.box(90, y + 3, 560, y + 9, Stone);
            for (int q = 0; q < 6; ++q) rocket_tube(p, 104 + q * 76 + r * 6, y, 10 + (q * 5 + r * 3) % 12);
            p.box(60, y, 581, y + 3, Fuse);
        }
        p.box(578, 242, 581, 307, Fuse); p.box(60, 180, 63, 245, Fuse); p.box(20, 304, 62, 307, Fuse); p.box(20, 286, 23, 307, Fuse);
        
        break;
    default: // Bomb shelter
        p.box(0, 200, W, H, Stone); p.box(0, 180, W, 200, Dirt);
        p.box(200, 226, 440, 300, Wall); p.box(212, 238, 428, 288, Empty); p.box(300, 226, 340, 238, Metal);
        p.house(230, 288, 50, 28, Wood, Wood); p.pour(360, 276, 410, 288, Seed);
        p.box(250, 130, 390, 176, C4); p.box(246, 176, 394, 180, Wood); p.box(319, 90, 321, 130, Fuse); p.box(240, 90, 321, 92, Fuse);
        p.house(60, 180, 90, 50, Wood, Wood); p.block(480, 180, 84, 4, Stone);
        break;
    }
}

void power(Pen &p, int k) noexcept
{
    switch (k)
    {
    case 0: // Circuit board
        p.box(60, 40, 580, 290, Wall); p.box(66, 46, 574, 284, Empty);
        p.box(80, 60, 100, 270, Battery);
        for (int q = 0; q < 6; ++q)
        {
            const int y = 70 + q * 34, x = 300 + (q % 3) * 60;
            p.box(100, y, x, y + 2, Metal); p.box(x, y, x + 2, y + 18, Metal); p.box(x, y + 17, 500, y + 19, Metal);
            p.frame(170, y - 6, 210, y + 8, 2, Wall); p.box(172, y, 208, y + 2, Metal); p.box(170, y, 172, y + 2, Metal); p.box(208, y, 210, y + 2, Metal);
            p.frame(520, y + 8, 566, y + 28, 2, Glass); p.box(522, y + 10, 564, y + 26, Gunpowder); p.box(518, y + 17, 522, y + 19, Metal);
        }
        break;
    case 1: // Switchboard
        p.box(0, 300, W, H, Stone); p.box(40, 40, 60, 280, Battery);
        for (int q = 0; q < 6; ++q)
        {
            const int y = 50 + q * 40, t[6] = {Firework, C4, Gunpowder, Coal, Oil, Methane};
            p.box(60, y, 240, y + 3, Metal); p.disc(240, y + 1, 4, 4, Metal); p.disc(276, y + 1, 4, 4, Metal); p.box(276, y, 460, y + 3, Metal);
            p.frame(460, y - 8, 520, y + 14, 3, Wall); p.box(463, y - 5, 517, y + 11, t[q]); p.box(458, y, 463, y + 3, Metal);
        }
        break;
    case 2: // Lightning rods
        ground(p, 292);
        for (int q = 0; q < 5; ++q)
        {
            const int x = 90 + q * 116; p.block(x - 30, 286, 60, 3 + (q * 3) % 7, Stone);
            const int up = 286 - (3 + (q * 3) % 7) * 18; p.box(x - 1, up - 46, x + 2, up, Metal);
            p.box(x + 34, up - 4, x + 37, 292, Metal); p.box(x, up - 4, x + 37, up - 1, Metal); p.box(x + 34, 292, x + 37, 300, Metal);
        }
        p.box(120, 298, 600, 301, Metal); p.box(596, 230, 599, 300, Metal); p.frame(576, 200, 620, 234, 4, Glass); p.box(580, 204, 616, 230, Firework); p.box(580, 200, 616, 204, Empty);
        break;
    case 3: // Detonators
        p.box(0, 306, W, H, Stone); p.box(20, 60, 40, 240, Battery);
        for (int q = 0; q < 5; ++q)
        {
            const int y = 80 + q * 34, x = 520 - q * 90;
            p.box(40, y, 80, y + 3, Metal); p.box(94, y, x + 3, y + 3, Metal); p.box(x, y, x + 3, 262, Metal);
            p.box(x - 26, 262, x + 28, 296, C4); p.box(x - 30, 296, x + 32, 306, Stone);
        }
        for (int q = 0; q < 5; ++q) { p.box(536 - q * 90, 180 + q * 18, 562 - q * 90, 262, Stone); }
        break;
    case 4: // Spiral
        {
            int x0 = 200, y0 = 30, x1 = 440, y1 = 270;
            p.box(150, 30, 176, 70, Battery); p.box(176, 30, 200, 33, Metal);
            while (x1 - x0 > 60)
            {
                p.box(x0, y0, x1, y0 + 3, Metal); p.box(x1 - 3, y0, x1, y1, Metal); p.box(x0 + 30, y1 - 3, x1, y1, Metal);
                p.box(x0 + 30, y0 + 30, x0 + 33, y1, Metal);
                x0 += 30; y0 += 30; x1 -= 30; y1 -= 30;
            }
            p.box(x0, y0, x0 + 14, y0 + 3, Metal); p.box(x0 + 11, y0, x0 + 14, y0 + 10, Metal); p.box(x0 + 8, y0 + 10, x1 - 6, y1 - 6, C4);
        }
        p.box(0, 300, W, H, Stone);
        break;
    case 5: // Neon sign
        p.box(0, 300, W, H, Stone); p.frame(60, 90, 580, 230, 5, Wall); p.box(100, 230, 108, 300, Metal); p.box(530, 230, 538, 300, Metal);
        letters(p, 128, 100, 16, "BANG"); p.box(128, 206, 496, 210, Metal);
        p.box(300, 212, 340, 224, Battery); p.box(318, 208, 322, 212, Metal);
        break;
    case 6: // Battery bank
        p.box(0, 296, W, H, Stone);
        for (int b = 0; b < 4; ++b) for (int a = 0; a < 5; ++a) p.box(60 + a * 40, 140 + b * 40, 84 + a * 40, 166 + b * 40, Battery);
        for (int b = 0; b < 4; ++b) p.box(56, 166 + b * 40, 290, 169 + b * 40, Metal);
        p.box(287, 100, 290, 292, Metal); p.box(290, 100, 600, 103, Metal);
        for (int q = 0; q < 5; ++q) { const int x = 330 + q * 60; p.box(x, 103, x + 3, 150 + q * 20, Metal); p.disc(x + 1, 156 + q * 20, 12, 12, Metal); p.disc(x + 1, 156 + q * 20, 7, 7, Glass); }
        p.block(330, 296, 260, 1, Stone);
        break;
    case 7: // Pylons
        p.hills(286, 24, Dirt, 10, 3);
        {
            int px = 60, py = p.top(60) - 78;
            pylon(p, 60, p.top(60) + 3, 84);
            p.box(20, p.top(30) - 30, 46, p.top(30) + 6, Battery); p.line(44, p.top(30) - 28, px, py + 3, 1, Metal);
            for (int q = 0; q < 5; ++q)
            {
                if (q == 0) continue;
                const int x = 60 + q * 100, y = p.top(x) + 3; pylon(p, x, y, 84);
                { for (int a = px; a <= x; ++a) { const int s = (a - px) * (x - a) / 180; p.box(a, py + (y - 81 - py) * (a - px) / (x - px) + s, a + 1, py + (y - 81 - py) * (a - px) / (x - px) + s + 3, Metal); } }
                px = x; py = y - 81;
            }
            const int f = p.top(530); p.box(490, f, W, H, Stone); p.block(500, f, 48, 3, Stone); p.block(560, f, 60, 5, Stone); p.line(px, py + 1, 506, f - 52, 1, Metal); p.box(503, f - 54, 506, f - 44, Metal);
        }
        break;
    case 8: // Tesla coils
        p.box(0, 296, W, H, Stone);
        for (int q = 0; q < 4; ++q)
        {
            const int x = 100 + q * 146; p.box(x - 20, 276, x + 21, 296, Battery); p.box(x - 2, 150, x + 3, 276, Metal);
            for (int y = 170; y < 270; y += 8) p.box(x - 9, y, x + 10, y + 3, Metal);
            p.disc(x, 136, 22, 18, Metal);
        }
        for (int q = 0; q < 3; ++q) { const int x = 173 + q * 146; p.ring(x, 80, 24, 4, Glass); p.disc(x, 80, 19, 19, Methane); p.box(x - 1, 0, x + 2, 56, Metal); }
        break;
    default: // Festive tree
        p.hills(286, 4, Snow, 8, 1); p.temper(0, 270, W, H, -10);
        p.box(310, 250, 330, 296, Wood);
        for (int q = 0; q < 4; ++q) p.roof(320, 40 + q * 46, 50 + q * 26, 74, Plant);
        for (int q = 0; q < 4; ++q) { const int y = 96 + q * 46, a = 30 + q * 26; p.line(320 - a, y + 8, 320 + a, y, 1, Metal); p.box(320 + a - 2, y, 320 + a + 1, 280, Metal); }
        for (int q = 0; q < 14; ++q) p.disc(320 - 80 + p.r(160), 130 + p.r(110), 4, 4, Glass);
        p.box(319, 22, 322, 42, Metal); p.box(312, 28, 329, 31, Metal);
        p.box(330, 280, 520, 283, Metal); p.box(534, 270, 554, 292, Battery); p.box(520, 296, 560, 300, Stone);
        for (int q = 0; q < 3; ++q) { p.frame(180 + q * 36, 262, 208 + q * 36, 284, 3, Wood); p.box(183 + q * 36, 265, 205 + q * 36, 281, q == 1 ? Firework : q ? Seed : Coal); }
        break;
    }
}

void challenges(Pen &p, int k) noexcept
{
    switch (k)
    {
    case 0: // Put it out
        p.box(0, 280, W, H, Stone); p.house(230, 280, 180, 100, Wood, Wood); p.box(233, 230, 407, 234, Wood);
        p.light(240, 262, 280, 277); p.light(234, 226, 260, 234);
        p.tank(20, 190, 130, 280, 5, Metal); p.pour(25, 200, 125, 275, Water); p.tree(520, 80); p.tree(600, 60);
        break;
    case 1: // Water the seeds
        p.box(0, 300, W, H, Stone); p.box(400, 260, W, H, Stone); p.slope(340, 300, 400, 260, Stone);
        p.disc(520, 262, 96, 34, Empty); p.box(420, 226, 620, 260, Empty);
        p.tank(40, 80, 200, 170, 6, Stone); p.box(46, 92, 194, 164, Water); p.box(60, 170, 70, 300, Stone); p.box(170, 170, 180, 300, Stone);
        p.box(260, 200, 272, 300, Stone); p.pine(410, 50); p.palm(628, 50, -10);
        break;
    case 2: // Reach the fuse
        p.box(80, 20, 560, 300, Stone); p.box(0, 300, W, H, Stone);
        for (int q = 0; q < 6; ++q) { p.box(96, 40 + q * 42, 544, 62 + q * 42, Empty); if (q) p.box(q & 1 ? 520 : 96, 20 + q * 42, q & 1 ? 544 : 120, 42 + q * 42, Empty); }
        p.box(80, 40, 96, 62, Empty); p.box(110, 270, 360, 272, Fuse); p.box(360, 252, 420, 272, Firework);
        p.box(380, 200, 400, 210, Wall); p.box(300, 124, 304, 146, Wood);
        break;
    case 3: // Save the village
        p.box(0, 300, W, H, Stone); p.slope(0, 150, 330, 296, Stone); p.line(0, 150, 330, 296, 3, Wall); p.spring(4, 126, 84, 128, Lava); p.spring(130, 188, 180, 190, Lava);
        for (int q = 0; q < 4; ++q) p.house(400 + q * 58, 300, 46, 36, Wood, Wood);
        p.pine(360, 50);
        break;
    case 4: // Fill the glass
        p.box(0, 300, W, H, Stone);
        for (int y = 120; y < 300; ++y) { const int a = 60 - (y - 120) / 9; p.box(320 - a, y, 326 - a, y + 1, Glass); p.box(314 + a, y, 320 + a, y + 1, Glass); }
        p.box(280, 292, 360, 300, Glass);
        break;
    case 5: // Break the vault
        p.box(0, 290, W, H, Stone); p.frame(230, 150, 410, 290, 14, Metal); p.frame(244, 164, 396, 276, 5, Glass); p.box(249, 200, 391, 271, Salt);
        p.box(0, 284, 100, 290, Sand); p.box(540, 284, W, 290, Sand);
        break;
    case 6: // Close the circuit
        p.box(0, 200, 200, H, Stone); p.box(440, 200, W, H, Stone); p.box(0, 306, W, H, Stone); p.pour(200, 280, 440, 306, Acid);
        p.box(200, 270, 204, 306, Wall); p.box(436, 270, 440, 306, Wall); p.box(200, 302, 440, 306, Wall);
        p.box(20, 176, 46, 200, Battery); p.box(46, 190, 200, 194, Metal);
        p.box(440, 190, 540, 194, Metal); p.box(536, 190, 540, 200, Metal);
        rocket_tube(p, 540, 200, 20); rocket_tube(p, 580, 200, 16); p.box(556, 197, 584, 199, Fuse);
        break;
    case 7: // Don't wake it
        p.box(0, 290, W, H, Stone); p.tank(180, 170, 460, 290, 10, Wall); p.pour(190, 220, 450, 280, Lava);
        p.box(270, 190, 370, 240, Wall); p.box(278, 198, 362, 232, C4); p.box(316, 180, 324, 198, Fuse); p.box(0, 284, 180, 290, Sand); p.box(460, 284, W, 290, Sand);
        p.block(60, 284, 60, 4, Stone); p.block(520, 284, 72, 5, Stone);
        break;
    case 8: // Melt the gate
        p.box(0, 300, W, H, Stone); p.box(0, 120, 12, 300, Stone); p.pour(12, 140, 240, 300, Water);
        p.box(240, 110, 262, 300, Stone); p.box(240, 250, 262, 290, Ice); p.temper(236, 246, 266, 294, -30);
        p.box(262, 286, W, 300, Dirt); p.sow(50, 300, 630); p.box(280, 250, 284, 286, Empty);
        break;
    default: // Drain the tank
        p.box(0, 300, W, H, Stone); p.box(0, 290, 230, 300, Wood); p.box(410, 290, W, 300, Wood);
        p.tank(230, 60, 410, 190, 8, Glass); p.pour(238, 76, 402, 182, Acid);
        p.box(240, 190, 250, 300, Glass); p.box(390, 190, 400, 300, Glass); p.box(290, 296, 350, 300, Void);
        p.house(60, 290, 100, 50, Wood, Wood); p.house(480, 290, 100, 50, Wood, Wood);
        break;
    }
}
} // namespace grain::maps
