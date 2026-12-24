// Grainfall - maps: machines, water, places.
// SPDX-License-Identifier: GPL-3.0-or-later
#include "maps_pen.hpp"

namespace grain::maps
{
namespace
{
// A hopper: walls that lean in to a gap at the bottom.
void hopper(Pen &p, int cx, int y0, int y1, int half, int gap, int t, int with) noexcept
{
    p.line(cx - half, y0, cx - gap - 3, y1, 2, t);
    p.line(cx + half, y0, cx + gap + 3, y1, 2, t);
    for (int y = y0 + 4; y < y1; ++y) // full, up to the walls
    {
        const int a = half - (half - gap - 3) * (y - y0) / (y1 - y0);
        p.pour(cx - a, y, cx + a, y + 1, with);
    }
}
// A flame that never dies, in a chamber that lets heat out only through its metal lid.
void burner(Pen &p, int x0, int x1, int y) noexcept // y: the lid's upper side; 26 high
{
    p.box(x0, y, x1, y + 26, Empty);
    p.frame(x0, y, x1, y + 26, 4, Wall);
    p.box(x0, y, x1, y + 4, Metal);
    p.spring(x0 + 4, y + 20, x1 - 4, y + 22, Fire);
}
void column(Pen &p, int x, int y0, int y1, int t) noexcept
{
    p.box(x - 5, y0, x + 6, y1, t);
    p.box(x - 9, y0, x + 10, y0 + 5, t);
    p.box(x - 9, y1 - 5, x + 10, y1, t);
}
void battlement(Pen &p, int x0, int x1, int y, int t) noexcept
{
    for (int x = x0; x + 6 <= x1; x += 12) p.box(x, y - 7, x + 6, y, t);
}
} // namespace

void machines(Pen &p, int k) noexcept
{
    switch (k)
    {
    case 2: // Galton board
        hopper(p, 320, 2, 62, 150, 2, Wall, Sand);
        // Single cells with gaps of one: each row moves a grain one step left or right.
        for (int y = 72; y < 232; y += 2)
            for (int x = 250 + (y / 2 & 1); x < 392; x += 2) p.dot(x, y, Wall);
        p.box(244, 68, 247, 312, Glass); p.box(394, 68, 397, 312, Glass);
        for (int x = 251; x < 394; x += 6) p.box(x, 236, x + 1, 312, Glass);
        p.box(244, 312, 397, H, Wall);
        break;
    case 3: // Zigzag
        // Grains slide only on slopes of 45 degrees.
        for (int q = 0; q < 4; ++q)
        {
            const int t[4] = {Sand, Salt, Gravel, Coal}, x = 14 + q * 156;
            hopper(p, x + 34, 4, 44, 40, 4, Metal, t[q]);
            for (int r = 0; r < 4; ++r)
            {
                const int y = 56 + r * 58;
                if (r & 1) p.line(x + 130, y, x + 60, y + 70, 1, Metal); else p.line(x + 10, y, x + 80, y + 70, 1, Metal);
            }
        }
        p.box(0, 312, W, H, Stone);
        break;
    case 4: // Distillery
        p.box(0, 300, W, H, Stone); burner(p, 60, 230, 274);
        p.box(60, 190, 66, 274, Glass); p.box(224, 212, 230, 274, Glass);
        p.box(66, 212, 224, 274, SaltWater);
        // Steam lasts a few seconds, so the cold roof is low; it rises to the right, over the tank.
        p.line(63, 190, 340, 130, 3, Metal); p.box(336, 130, 342, 236, Metal);
        p.temper(60, 100, 350, 210, -30);
        p.tank(236, 236, 346, 300, 5, Glass);
        break;
    case 5: // Rain maker
        p.box(0, 306, W, H, Stone); p.box(0, 280, W, 306, Stone); burner(p, 100, 540, 280);
        p.box(0, 250, 100, 280, Stone); p.box(540, 250, W, 280, Stone);
        p.box(100, 256, 540, 280, Water);
        // Steam fades, so the sea is topped up from both sides when it runs low.
        p.spring(98, 258, 100, 278, Water); p.spring(540, 258, 542, 278, Water);
        p.line(60, 190, 320, 154, 4, Metal); p.line(320, 154, 580, 190, 4, Metal);
        p.temper(0, 140, W, 200, -30);
        break;
    case 6: // Glass works
        p.box(0, 306, W, H, Stone);
        for (int q = 0; q < 3; ++q)
        {
            const int x = 130 + q * 190;
            hopper(p, x, 10, 70, 66, 2, Wall, Sand);
            // Two walls of white-hot lava that never cools.
            p.box(x - 40, 90, x - 8, 230, Wall); p.box(x + 8, 90, x + 40, 230, Wall);
            p.spring(x - 9, 100, x - 8, 220, Fire); p.spring(x + 8, 100, x + 9, 220, Fire);
            p.box(x - 34, 96, x - 12, 224, Lava); p.box(x + 12, 96, x + 34, 224, Lava);
            for (int y = 100; y < 220; y += 6) { p.box(x - 12, y, x - 7, y + 4, Metal); p.box(x + 7, y, x + 12, y + 4, Metal); }
            p.temper(x - 34, 96, x + 35, 224, 3000);
            p.tank(x - 50, 262, x + 50, 306, 5, Stone);
        }
        break;
    case 7: // Smelter
        p.box(0, 300, W, H, Stone);
        p.tank(110, 60, 290, 160, 8, Wall);
        for (int q = 0; q < 5; ++q) { p.box(118, 82 + q * 14, 282, 88 + q * 14, Scrap); p.box(118, 88 + q * 14, 282, 96 + q * 14, Thermite); }
        p.box(192, 152, 208, 160, Metal); // the plug melts too
        p.box(199, 40, 201, 120, Fuse); p.box(90, 40, 201, 42, Fuse);
        p.line(150, 196, 430, 240, 3, Wall); p.box(146, 176, 153, 196, Wall);
        for (int q = 0; q < 3; ++q) p.tank(424 + q * 62, 256, 492 + q * 62, 300, 6, Wall);
        break;
    case 8: // Cascade
        p.box(0, 312, W, H, Stone); p.box(560, 308, W, 312, Void);
        for (int q = 0; q < 6; ++q)
        {
            const int x = 30 + q * 94, y = 60 + q * 40;
            p.tank(x, y, x + 100, y + 32, 5, Stone); p.box(x + 95, y, x + 100, y + 8, Empty);
        }
        p.spring(40, 30, 120, 32, Water);
        break;
    case 9: // Mixing plant
        p.box(0, 310, W, H, Stone);
        for (int q = 0; q < 3; ++q)
        {
            const int x = 150 + q * 170, t[3] = {Oil, Sand, Water};
            hopper(p, x, 16, 90, 70, 3, Metal, t[q]);
            if (q != 1) p.line(x + (q ? 12 : -12), 100, q ? 380 : 260, 150, 2, Metal);
        }
        p.box(134, 90, 138, 103, Metal); p.box(502, 90, 506, 103, Metal);
        p.tank(220, 190, 420, 310, 6, Glass);
        break;
    case 10: // Geyser
        p.box(0, 210, W, H, Stone);
        p.disc(320, 280, 90, 22, Wall); p.disc(320, 280, 84, 17, Empty); p.box(230, 286, 410, 297, Lava);
        for (int y = 286; y < 300; ++y) for (int x = 230; x < 410; ++x) if (p.type(x, y) == Lava && (x - 320) * (x - 320) > 84 * 84) p.dot(x, y, Stone);
        p.box(222, 296, 418, 302, Wall); p.box(222, 270, 232, 300, Wall); p.box(408, 270, 418, 300, Wall);
        p.box(312, 200, 328, 268, Empty);
        p.box(312, 200, 314, 262, Wall); p.box(326, 200, 328, 262, Wall);
        p.box(160, 198, 312, 212, Stone); p.box(328, 198, 480, 212, Stone); p.box(180, 192, 306, 206, Water); p.box(334, 192, 460, 206, Water);
        p.box(160, 190, 172, 212, Stone); p.box(468, 190, 480, 212, Stone);
        p.box(306, 200, 312, 203, Empty); p.box(328, 200, 334, 203, Empty);
        p.box(312, 200, 314, 204, Empty); p.box(326, 200, 328, 204, Empty);
        p.spring(186, 188, 196, 189, Water); p.spring(444, 188, 454, 189, Water);
        break;
    default: // Grain silos
        p.box(0, 306, W, H, Stone);
        for (int q = 0; q < 4; ++q)
        {
            const int x = 40 + q * 150, t[4] = {Sand, Salt, Seed, Coal};
            p.box(x, 60, x + 5, 220, Metal); p.box(x + 105, 60, x + 110, 220, Metal); p.roof(x + 55, 34, 64, 26, Metal);
            hopper(p, x + 55, 220, 256, 52, 6, Metal, t[q]);
            p.pour(x + 5, 76, x + 105, 220, t[q]);
            p.box(x + 46, 254, x + 65, 260, Wood);
            p.box(x + 2, 250, x + 8, 306, Metal); p.box(x + 102, 250, x + 108, 306, Metal); p.line(x + 5, 216, x + 5, 254, 1, Metal); p.line(x + 105, 216, x + 105, 254, 1, Metal);
        }
        break;
    }
}

void waters(Pen &p, int k) noexcept
{
    switch (k)
    {
    case 0: // Aquarium
        p.box(0, 300, W, H, Wood);
        p.tank(60, 60, 580, 300, 6, Glass); p.box(66, 280, 574, 294, Sand); p.box(66, 76, 574, 280, Water);
        p.box(250, 200, 390, 284, Stone); p.box(260, 212, 380, 284, Water);
        for (const int x : {240, 376}) { p.box(x, 170, x + 24, 284, Stone); battlement(p, x, x + 24, 170, Stone); }
        p.box(310, 250, 330, 284, Water);
        for (const int x : {110, 160, 450, 520}) p.disc(x, 276, 16, 12, Stone);
        for (int q = 0; q < 6; ++q) { const int x = 100 + p.r(420), y = 100 + p.r(80); p.disc(x, y, 7, 3, Metal); p.roof(x + 9, y - 3, 3, 6, Metal); }
        break;
    case 1: // Fountain
        p.box(0, 296, W, H, Stone);
        p.tank(150, 268, 490, 296, 6, Stone); p.pour(156, 276, 484, 290, Water);
        p.box(314, 90, 326, 290, Stone);
        p.tank(210, 206, 430, 224, 5, Stone); p.tank(258, 146, 382, 164, 5, Stone); p.tank(290, 98, 350, 114, 5, Stone);
        p.box(316, 84, 324, 98, Stone); p.spring(296, 80, 344, 82, Water);
        p.box(156, 288, 484, 290, Void); p.box(156, 284, 484, 288, Stone); p.box(156, 268, 158, 286, Empty);
        p.box(130, 292, 150, 296, Void); p.box(490, 292, 510, 296, Void);
        p.box(0, 288, 130, 296, Dirt); p.box(510, 288, W, 296, Dirt); p.sow(16, 6, 122); p.sow(16, 518, 634);
        break;
    case 2: // Canal locks
        p.box(0, 296, W, H, Stone); p.box(0, 180, 200, H, Stone); p.box(200, 230, 420, H, Stone); p.box(420, 280, W, H, Stone);
        p.box(0, 110, 8, 180, Stone);
        p.pour(8, 124, 196, 180, Water); p.box(196, 112, 202, 180, Wood);
        p.pour(202, 178, 416, 230, Water); p.box(416, 164, 422, 230, Wood); p.pour(422, 240, W, 280, Water);
        p.box(60, 120, 140, 132, Wood); p.box(66, 120, 134, 126, Empty); p.box(80, 106, 110, 120, Wood);
        break;
    case 3: // Oil spill
        p.box(0, 306, W, H, Stone); p.box(0, 210, W, 306, SaltWater);
        p.box(120, 176, 470, 236, Metal); p.box(128, 184, 462, 228, Oil); p.box(110, 170, 480, 178, Metal);
        p.box(462, 200, 470, 206, Empty); p.box(120, 226, 136, 236, SaltWater); p.box(454, 226, 470, 236, SaltWater);
        p.box(128, 226, 136, 228, Metal); p.box(454, 226, 462, 228, Metal); p.box(128, 218, 134, 228, Metal);
        p.box(140, 120, 190, 170, Metal); p.box(150, 130, 160, 140, Glass); p.box(168, 130, 178, 140, Glass); p.box(200, 140, 212, 170, Metal);
        p.box(600, 190, W, H, Stone); p.palm(622, 50, -10);
        break;
    case 4: // Liquid layers
        p.tank(140, 40, 500, 300, 8, Glass); p.box(100, 300, 540, H, Stone);
        for (int y = 60; y < 292; y += 8) for (int x = 148; x < 492; x += 8) { const int t[5] = {Water, Oil, SaltWater, Oil, Water}; p.box(x, y, x + 8, y + 8, t[p.r(5)]); }
        for (int q = 0; q < 700; ++q) p.dot(148 + p.r(344), 60 + p.r(230), Sand);
        break;
    case 5: // Hot springs
        p.box(0, 300, W, H, Stone);
        for (int q = 0; q < 4; ++q)
        {
            const int x = q * 160, y = 160 + q * 34;
            p.box(x, y, x + 160, H, Stone);
            p.disc(x + 84, y, 60, 22, Water); p.box(x + 20, y - 24, x + 148, y + 2, Empty);
            p.temper(x + 20, y, x + 148, y + 24, 78);
            p.box(x + 8, y - 5, x + 14, y, Stone); p.spring(x + 9, y - 6, x + 13, y - 5, Steam);
        }
        p.pine(8, 60); p.pine(166, 50); p.pine(328, 54); p.palm(626, 40, -8);
        break;
    case 6: // Sunken city
        p.hills(290, 6, Sand, 8, 3); p.pour(0, 90, W, H, SaltWater);
        for (int q = 0; q < 3; ++q)
        {
            const int x = 60 + q * 190, y = 288, h = 70 + (q & 1) * 24;
            p.box(x, y - 6, x + 140, 310, Stone); p.box(x + 4, y - h, x + 136, y - 6, Stone); p.box(x + 14, y - h + 10, x + 126, y - 6, Empty);
            p.roof(x + 70, y - h - 30, 76, 30, Stone);
            for (int a = x + 34; a < x + 120; a += 24) column(p, a, y - h + 10, y - 6, Stone);
        }
        break;
    case 7: // Flood
        p.box(0, 300, W, H, Stone); p.slope(0, 170, 200, 300, Stone); p.box(0, 160, 60, 172, Stone);
        p.spring(2, 130, 60, 132, Water);
        for (int q = 0; q < 5; ++q) p.house(212 + q * 84, 300, 64, 42 + p.r(20), q & 1 ? Stone : Wood, Wood);
        p.pine(120, 50); p.pine(160, 44);
        break;
    case 8: // Acid lake
        p.box(0, 300, W, H, Glass); p.tank(20, 200, 620, 300, 10, Glass); p.pour(30, 226, 610, 290, Acid);
        p.box(0, 120, 90, 126, Glass); p.box(550, 120, W, 126, Glass); p.box(90, 120, 550, 126, Wood);
        for (int x = 130; x < 540; x += 60) p.line(x, 0, x, 120, 0, Metal);
        for (int q = 0; q < 5; ++q) { const int t[5] = {Stone, Metal, Wood, Ice, Coal}; p.box(120 + q * 90, 90, 150 + q * 90, 120, t[q]); }
        break;
    default: // Plumbing
        p.box(0, 308, W, H, Stone); p.spring(54, 8, 96, 10, Water);
        for (int y = 24; y < 262; y += 44)
        {
            const bool left = (y / 44 & 1) != 0;
            p.box(40, y, 600, y + 4, Metal); p.box(40, y + 40, 600, y + 44, Metal);
            p.box(40, y, 44, y + 44, Metal); p.box(596, y, 600, y + 44, Metal);
            if (y == 24) p.box(48, y, 102, y + 4, Empty);
            p.box(left ? 50 : 570, y + 40, left ? 66 : 588, y + 44, Empty);
            for (int x = 200; x < 540; x += 120) p.box(x, y + 34, x + 4, y + 40, Metal);
        }
        for (int y = 24 + 44; y < 262; y += 44) { const bool left = (((y - 44) / 44) & 1) != 0; p.box(left ? 50 : 570, y, left ? 66 : 588, y + 4, Empty); }
        break;
    }
}

void places(Pen &p, int k) noexcept
{
    switch (k)
    {
    case 0: // City
        p.box(0, 292, W, H, Stone);
        for (int x = 12; x < 600;) { const int wide = 36 + p.r(4) * 12; p.block(x, 292, wide, 4 + p.r(10), p.r(3) ? Stone : Metal); x += wide + 8 + p.r(12); }
        break;
    case 1: // Castle
        p.box(0, 280, W, H, Stone); p.disc(320, 282, 290, 30, Water); p.box(0, 240, W, 270, Empty); p.box(0, 270, 34, 290, Dirt); p.box(606, 270, W, 290, Dirt);
        p.box(120, 262, 520, H, Stone);
        p.box(150, 190, 490, 262, Stone); p.box(160, 202, 480, 262, Empty); battlement(p, 150, 490, 190, Stone);
        for (const int x : {130, 474}) { p.frame(x, 130, x + 40, 262, 7, Stone); battlement(p, x, x + 40, 130, Stone); }
        p.frame(276, 110, 364, 262, 7, Stone); battlement(p, 276, 364, 110, Stone); p.box(306, 226, 334, 262, Wood);
        for (int y = 134; y < 210; y += 32) { p.box(283, y + 18, 357, y + 22, Wood); p.box(314, y, 326, y + 12, Glass); }
        p.box(319, 76, 321, 110, Wood); p.roof(332, 78, 11, 14, Wood);
        p.box(34, 262, 120, 266, Wood); p.box(520, 262, 606, 266, Wood);
        break;
    case 2: // Pyramids
        p.hills(286, 5, Sand, 14, 1);
        for (int q = 0; q < 3; ++q)
        {
            const int x = 130 + q * 190, h = q == 1 ? 190 : 120, y = 292;
            for (int a = 0; a < h; a += 10) p.box(x - a * 5 / 6 - 6, y - h + a, x + a * 5 / 6 + 6, y - h + a + 10, Stone);
            if (q == 1) { p.box(x - 30, 216, x + 30, 250, Empty); p.box(x - 12, 238, x + 12, 250, Metal); p.pour(x - 10, 230, x + 10, 238, Salt); p.box(x + 30, 240, x + 160, 250, Empty); p.pour(x + 40, 240, x + 120, 250, Sand); }
        }
        p.palm(34, 56, 12); p.palm(606, 60, -14);
        break;
    case 3: // Lighthouse
        p.box(0, 306, W, H, Stone); p.pour(0, 240, W, 306, SaltWater);
        for (int x = 210; x < 440; ++x) { const int d = (x - 325) * (x - 325) / 170; p.box(x, 214 + d + p.r(3), x + 1, H, Stone); }
        for (int y = 90; y < 216; ++y) { const int a = 14 + (y - 90) / 11; p.box(325 - a, y, 325 + a, y + 1, (y / 21) & 1 ? Wall : Stone); }
        for (int y = 104; y < 214; ++y) p.box(318, y, 332, y + 1, Empty);
        p.box(304, 84, 346, 90, Metal); p.box(308, 62, 311, 84, Glass); p.box(339, 62, 342, 84, Glass); p.roof(325, 44, 24, 18, Metal);
        p.spring(319, 82, 331, 84, Fire);
        p.box(520, 236, 600, 250, Wood); p.box(526, 230, 594, 244, Empty); p.line(560, 236, 560, 180, 1, Wood); p.roof(574, 184, 18, 40, Wood);
        break;
    case 4: // Pirate ship
        p.box(0, 306, W, H, Stone); p.box(0, 230, W, 306, SaltWater);
        for (int y = 190; y < 270; ++y) { const int a = (y - 190); p.box(120 + a, y, 510 - a * 3 / 4, y + 1, Wood); if (y > 197 && y < 262) p.box(128 + a, y, 502 - a * 3 / 4, y + 1, Empty); }
        p.box(120, 170, 200, 192, Wood); p.box(128, 177, 192, 190, Empty); p.line(505, 192, 580, 150, 2, Wood);
        p.box(190, 226, 470, 230, Wood);
        for (const int x : {230, 330, 430}) { p.box(x - 2, 40, x + 3, 192, Wood); for (int y = 60; y < 170; y += 50) { p.box(x - 34, y, x + 35, y + 3, Wood); p.box(x - 30, y + 3, x + 31, y + 36, Plant); } }
        p.pour(230, 244, 330, 262, Gunpowder); p.pour(340, 250, 400, 262, Salt);
        for (int x = 250; x < 450; x += 50) p.box(x, 206, x + 18, 212, Metal);
        break;
    case 5: // Space station
        for (int q = 0; q < 90; ++q) p.dot(p.r(W), p.r(H), Wall);
        p.box(100, 154, 540, 178, Metal); p.box(106, 160, 534, 172, Empty);
        for (const int x : {150, 320, 490}) { p.ring(x, 166, 44, 5, Glass); p.disc(x, 166, 38, 38, Empty); p.box(x - 38, 178, x + 39, 184, Metal); }
        p.disc(150, 194, 26, 8, Dirt); p.box(126, 184, 175, 190, Dirt); p.sow(6, 130, 170);
        p.box(300, 172, 340, 178, Battery); p.pour(470, 166, 510, 178, Salt);
        for (const int x : {60, 562}) { p.box(x - 40, 110, x + 58, 116, Metal); p.box(x - 40, 216, x + 58, 222, Metal); p.box(x + 6, 110, x + 12, 222, Metal); for (int a = x - 36; a < x + 54; a += 16) { p.box(a, 116, a + 12, 140, Glass); p.box(a, 192, a + 12, 216, Glass); } }
        p.box(100, 163, 66, 169, Metal); p.box(68, 163, 100, 169, Metal); p.box(540, 163, 570, 169, Metal);
        p.frame(280, 240, 360, 290, 5, Metal); p.box(285, 245, 355, 285, Methane); p.box(317, 208, 323, 240, Metal);
        break;
    case 6: // Temple
        p.hills(290, 4, Dirt, 8, 2);
        for (int q = 0; q < 5; ++q) p.box(130 + q * 14, 280 - q * 8, 510 - q * 14, 300, Stone);
        for (int x = 210; x <= 430; x += 44) column(p, x, 150, 248, Stone);
        p.box(188, 134, 452, 150, Stone); p.roof(320, 84, 146, 50, Stone); p.roof(320, 102, 70, 24, Empty);
        for (const int x : {150, 488}) { p.box(x - 3, 240, x + 4, 282, Stone); p.box(x - 10, 232, x + 11, 240, Stone); p.spring(x - 5, 230, x + 6, 232, Fire); }
        p.disc(320, 226, 8, 10, Metal); p.box(308, 236, 332, 248, Metal);
        p.palm(50, 80, 14); p.palm(596, 80, -14);
        break;
    case 7: // Treehouse
        p.hills(284, 6, Dirt, 12, 6);
        p.line(320, 300, 316, 90, 13, Wood); p.line(318, 170, 190, 110, 6, Wood); p.line(318, 150, 450, 90, 6, Wood);
        p.house(130, 112, 100, 46, Wood, Wood); p.box(120, 112, 250, 117, Wood);
        p.house(410, 92, 86, 42, Wood, Wood); p.box(400, 92, 512, 97, Wood);
        for (int y = 124; y < 280; y += 12) p.box(150, y, 166, y + 2, Wood);
        p.box(148, 117, 151, 282, Wood); p.box(165, 117, 168, 282, Wood);
        for (int y = -58; y < 58; ++y) for (int x = -110; x < 110; ++x) if (x * x / 4 + y * y < 54 * 54 && p.r(8)) p.pour(318 + x, 48 + y, 319 + x, 49 + y, Plant);
        p.tree(40, 60); p.tree(590, 66);
        break;
    case 8: // Farm
        p.box(0, 290, W, H, Stone); p.box(0, 276, W, 290, Dirt);
        p.box(40, 276, 170, 290, Stone); p.house(46, 276, 118, 74, Wood, Wood); p.pour(52, 240, 158, 273, Seed);
        p.box(190, 276, 240, 290, Stone); p.tank(194, 170, 236, 276, 4, Metal); p.roof(215, 148, 26, 22, Metal); p.pour(198, 190, 232, 272, Sand);
        for (int x = 262; x < 620; x += 3) if ((x / 60) & 1) p.dot(x, 275, Seed);
        p.box(250, 262, 253, 276, Wood); for (int x = 250; x < 636; x += 24) p.box(x, 264, x + 2, 276, Wood);
        p.tree(430, 70);
        break;
    default: // Submarine
        p.hills(296, 8, Sand, 8, 4); p.pour(0, 30, W, H, SaltWater);
        p.disc(310, 170, 180, 46, Metal); p.disc(310, 170, 172, 38, Empty);
        p.box(270, 96, 330, 130, Metal); p.box(276, 102, 324, 136, Empty); p.box(306, 60, 310, 96, Metal); p.box(306, 60, 322, 64, Metal);
        for (int x = 180; x < 460; x += 46) { p.disc(x, 158, 8, 8, Glass); }
        p.box(170, 184, 450, 188, Metal); p.box(200, 176, 230, 184, Battery); p.pour(350, 172, 410, 184, Sand);
        p.box(486, 140, 500, 200, Metal); p.box(478, 164, 492, 176, Metal);
        p.disc(560, 288, 30, 14, Stone); p.disc(90, 292, 40, 18, Stone);
        break;
    }
}
} // namespace grain::maps
