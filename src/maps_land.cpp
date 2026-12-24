// Grainfall - maps: nature, fire & lava, ice & snow.
// SPDX-License-Identifier: GPL-3.0-or-later
#include "maps_pen.hpp"

namespace grain::maps
{
namespace
{
// A cloud that rains (or snows): drops come out of it here and there.
void cloud(Pen &p, int x, int y, int half, int t) noexcept
{
    for (int a = -half; a <= half; a += 14) p.spring(x + a, y + (a / 14 & 1) * 3, x + a + 1, y + (a / 14 & 1) * 3 + 1, t);
}
void mountain(Pen &p, int cx, int tip, int base, int half, int t) noexcept
{
    for (int y = tip; y < base; ++y)
    {
        const int a = half * (y - tip) / (base - tip) + p.r(3);
        p.box(cx - a, y, cx + a + 1, y + 1, t);
    }
}
// A bowl of stone with earth in it: earth alone would fall out of the sky.
void island(Pen &p, int cx, int y, int half) noexcept
{
    for (int x = -half; x <= half; ++x)
    {
        const int d = (half * half - x * x) * 2 / (half * 3) + 3 + p.r(3);
        p.box(cx + x, y, cx + x + 1, y + d, Stone);
        if (x > -half + 5 && x < half - 5) p.box(cx + x, y, cx + x + 1, y + (d > 14 ? 9 : d / 2), Dirt);
    }
}
void snowman(Pen &p, int x, int y, int q) noexcept
{
    // Ice inside, so it stays round; snow would slump.
    p.disc(x, y - q, q, q, Ice);
    p.disc(x, y - q * 5 / 2, q * 7 / 10, q * 7 / 10, Ice);
    p.disc(x, y - q * 18 / 5, q / 2, q / 2, Ice);
    p.box(x - q / 2 - 2, y - q * 41 / 10, x + q / 2 + 3, y - q * 41 / 10 + 2, Wood);
    p.box(x - q / 3, y - q * 51 / 10, x + q / 3 + 1, y - q * 41 / 10, Wood);
    p.line(x - q / 2, y - q * 5 / 2, x - q * 3 / 2, y - q * 7 / 2, 0, Wood);
    p.line(x + q / 2, y - q * 5 / 2, x + q * 3 / 2, y - q * 7 / 2, 0, Wood);
    for (int k = 0; k < 3; ++k) p.box(x - 1, y - q * 3 + k * q / 2, x + 1, y - q * 3 + k * q / 2 + 2, Stone);
    p.box(x - q / 4 - 1, y - q * 37 / 10, x - q / 4 + 1, y - q * 37 / 10 + 2, Stone);
    p.box(x + q / 4, y - q * 37 / 10, x + q / 4 + 2, y - q * 37 / 10 + 2, Stone);
}
void igloo(Pen &p, int x, int y, int q) noexcept
{
    for (int b = -q; b < 0; ++b)
        for (int a = -q; a <= q; ++a)
            if (const int d = a * a + b * b; d <= q * q && d > (q - 6) * (q - 6)) p.dot(x + a, y + b, Ice);
    p.box(x + q - 8, y - 14, x + q + 10, y, Ice);
    p.box(x + q - 9, y - 10, x + q + 10, y, Empty);
}
void fire_place(Pen &p, int x, int y) noexcept
{
    p.box(x - 12, y - 4, x + 13, y, Stone);
    p.box(x - 8, y - 4, x + 9, y - 2, Empty);
    p.spring(x - 7, y - 3, x + 8, y - 1, Fire);
}
} // namespace

void nature(Pen &p, int k) noexcept
{
    switch (k)
    {
    case 1: // Waterfall
        p.hills(286, 4, Sand, 5);
        p.slope(0, 100, 250, 120, Stone);
        p.box(196, 118, 262, 132, Stone);
        p.pour(0, 92, 190, 120, Water);
        p.spring(0, 82, 120, 84, Water);
        p.box(420, 262, 460, H, Stone);
        p.pour(250, 268, 420, 300, Water);
        p.box(632, 270, W, 284, Void);
        p.tree(540, 80); p.tree(600, 56); p.pine(500, 60);
        break;
    case 2: // Forest
        p.hills(262, 18, Dirt, 12);
        for (int x = 24; x < W - 10; x += 34 + p.r(12)) { if (p.r(3) != 0) p.tree(x, 58 + p.r(50)); else p.pine(x, 70 + p.r(50)); }
        break;
    case 3: // Oasis
        p.hills(250, 26, Sand, 26, 2);
        p.disc(330, 262, 100, 34, Stone);
        p.disc(330, 256, 90, 28, Water);
        p.box(230, 200, 430, 252, Empty);
        p.palm(226, 74, -18); p.palm(250, 54, 14); p.palm(424, 80, 20); p.palm(446, 56, 26);
        p.spring(328, 283, 332, 284, Water);
        break;
    case 4: // Mountain lake
        p.box(0, 290, W, H, Stone);
        mountain(p, 110, 60, 300, 190, Stone); mountain(p, 530, 84, 300, 170, Stone);
        p.pour(150, 246, 500, 290, Water);
        p.snowfall(66, 156, 5); p.snowfall(490, 574, 5);
        p.pine(176, 44); p.pine(464, 40); p.pine(30, 50); p.pine(610, 44);
        break;
    case 5: // Beach
        p.box(0, 300, W, H, Stone);
        p.slope(0, 206, 440, 300, Sand);
        p.pour(0, 252, W, 300, SaltWater);
        p.palm(40, 80, 22); p.palm(84, 62, 28);
        p.box(120, 200, 180, 226, Sand); p.box(116, 184, 132, 226, Sand); p.box(168, 184, 184, 226, Sand); p.box(143, 188, 157, 202, Sand);
        p.line(222, 252, 222, 196, 1, Wood); p.roof(222, 184, 26, 12, Wood);
        p.line(470, 250, 560, 250, 3, Wood); p.line(515, 250, 515, 188, 1, Wood); p.roof(530, 192, 24, 46, Wood);
        break;
    case 6: // Canyon
        p.box(0, 120, 230, H, Stone); p.box(410, 120, W, H, Stone); p.box(0, 290, W, H, Stone);
        for (int y = 130; y < 290; y += 22) { const int a = p.r(30); p.box(230, y, 236 + a, y + 11, Stone); p.box(404 - p.r(30), y, 410, y + 11, Stone); }
        for (int x = 230; x < 410; ++x) { const int d = (x - 320) * (x - 320) / 210; p.box(x, 126 + p.r(2), x + 1, 142 + d / 2, Stone); }
        p.pour(230, 272, 410, 290, Water);
        p.box(0, 114, 226, 120, Sand); p.box(414, 114, W, 120, Sand);
        p.palm(80, 50, 10); p.palm(520, 56, -12); p.palm(600, 40, 8);
        break;
    case 7: // Flower meadow
        p.hills(270, 12, Dirt, 22, 3);
        p.sow(170, 6, W - 6);
        cloud(p, 120, 24, 80, Water); cloud(p, 330, 14, 90, Water); cloud(p, 540, 28, 70, Water);
        break;
    case 8: // Floating islands
        island(p, 130, 190, 90); island(p, 345, 116, 70); island(p, 520, 210, 84);
        p.tree(110, 74); p.tree(520, 80); p.pine(566, 46); p.sow(8, 70, 195); p.sow(5, 455, 505); p.sow(5, 310, 340);
        p.box(368, 108, 415, 116, Stone); p.box(374, 106, 408, 113, Water); p.spring(378, 100, 410, 101, Water);
        p.box(0, 316, W, H, Void);
        break;
    case 9: // Dripping cave
        p.box(0, 0, W, H, Stone);
        for (int q = 0; q < 9; ++q) p.disc(50 + q * 68, 150 + p.r(50), 62 + p.r(20), 50 + p.r(34), Empty);
        for (int q = 0; q < 26; ++q)
        {
            const int x = 20 + p.r(600); int y = 60;
            while (y < 200 && p.type(x, y) != Empty) ++y;
            if (y >= 170) continue; // rock all the way
            const int h = 16 + p.r(44);
            for (int a = 0; a < h; ++a) { const int b = (h - a) / 9; p.box(x - b, y + a - 4, x + b + 1, y + a - 3, Stone); }
            if (q % 3 == 0) p.spring(x, y + h - 4, x + 1, y + h - 3, Water);
        }
        p.pour(0, 226, W, 300, Water);
        break;
    default: // Swamp
        p.hills(268, 8, Mud, 16, 5);
        for (int x = 60; x < 600; x += 130)
        {
            p.disc(x, 272, 46, 24, Stone); p.disc(x, 268, 42, 20, Water); p.box(x - 50, 236, x + 50, 262, Empty);
            p.spring(x + 58, 260, x + 60, 262, Methane);
        }
        for (int x = 126; x < 640; x += 128)
        {
            const int y = p.top(x);
            p.line(x, y + 6, x + 4, y - 80, 3, Wood); p.line(x + 3, y - 50, x + 34, y - 84, 1, Wood); p.line(x + 2, y - 40, x - 26, y - 66, 1, Wood);
        }
        break;
    }
}

void fires(Pen &p, int k) noexcept
{
    switch (k)
    {
    case 1: // Twin volcanoes
        p.box(0, 292, W, H, Stone);
        for (const int x : {140, 500})
        {
            mountain(p, x, 60, 296, 150, Stone);
            p.box(x - 30, 60, x + 31, 108, Empty);
            p.disc(x, 236, 60, 34, Lava); p.box(x - 13, 100, x + 13, 215, Wall); p.box(x - 9, 100, x + 9, 230, Lava);
            p.spring(x - 24, 92, x + 25, 94, Lava);
        }
        for (int q = 0; q < 3; ++q) p.house(286 + q * 24, 292, 22, 22, Wood, Wood);
        break;
    case 2: // Lava lake
        p.box(0, 270, W, H, Stone); p.box(0, 180, 90, H, Stone); p.box(550, 180, W, H, Stone);
        p.pour(90, 226, 550, 270, Lava);
        p.box(250, 200, 390, 300, Stone);
        p.frame(262, 130, 378, 200, 6, Stone);
        for (const int x : {250, 364}) { p.box(x, 104, x + 26, 200, Stone); for (int a = 0; a < 26; a += 10) p.box(x + a, 97, x + a + 6, 104, Stone); }
        p.box(312, 178, 328, 194, Wood);
        p.box(90, 184, 250, 189, Metal); p.box(390, 184, 550, 189, Metal);
        break;
    case 3: // Campfire
        p.hills(270, 8, Dirt, 14, 4);
        for (int x = 20; x < 640; x += 60) if (x < 200 || x > 440) p.pine(x, 80 + p.r(50));
        {
            const int y = p.top(320);
            p.box(270, y, 370, y + 10, Stone);
            fire_place(p, 320, y);
            p.box(282, y - 6, 300, y, Wood); p.box(342, y - 6, 360, y, Wood);
            for (const int x : {236, 406}) { const int f = p.top(x); p.line(x - 22, f, x, f - 36, 1, Wood); p.line(x, f - 36, x + 22, f, 1, Wood); }
        }
        break;
    case 4: // Lava falls
        // Wall under the lava: it lets no heat out, so the lava stays liquid.
        p.box(0, 306, W, H, Stone); p.box(0, 302, W, 306, Void);
        for (int q = 0; q < 4; ++q)
        {
            const int y = 50 + q * 64;
            if (q & 1) p.line(570, y, 130, y + 52, 4, Wall); else p.line(70, y, 510, y + 52, 4, Wall);
            // Fed all along, or the thin end of the stream would set.
            for (int a = 30; a < 420; a += 90) { const int x = q & 1 ? 570 - a - 30 : 70 + a, b = y + a * 52 / 440 - 13; p.spring(x, b, x + 30, b + 1, Lava); }
            if (q & 1) p.box(566, y - 18, 575, y, Wall); else p.box(66, y - 18, 75, y, Wall);
        }
        break;
    case 5: // Forest fire
        p.hills(274, 10, Dirt, 12, 6);
        for (int x = 20; x < W - 10; x += 27) { if (p.r(2)) p.pine(x, 60 + p.r(40)); else p.tree(x, 50 + p.r(36)); }
        p.light(8, 200, 34, 262);
        break;
    case 6: // Oil field
        p.box(0, 200, W, H, Stone); p.box(0, 194, W, 200, Sand);
        for (int q = 0; q < 4; ++q)
        {
            const int x = 90 + q * 150;
            p.disc(x, 268, 52, 22, Oil);
            p.line(x - 24, 199, x - 4, 104, 1, Metal); p.line(x + 24, 199, x + 4, 104, 1, Metal);
            for (int y = 122; y < 190; y += 20) { const int a = 4 + (y - 104) * 20 / 95; p.line(x - a, y, x + a, y, 0, Metal); }
            p.box(x - 6, 98, x + 7, 104, Metal);
        }
        p.box(87, 194, 94, 250, Oil); p.spring(88, 192, 93, 193, Oil);
        break;
    case 7: // House on fire
        p.box(0, 280, W, H, Stone); p.box(0, 274, W, 280, Dirt);
        for (int q = 0; q < 5; ++q) { p.house(20 + q * 124, 274, 96, 60 + (q % 3) * 12, Wood, Wood); }
        p.light(24, 262, 60, 272);
        p.tree(8, 40);
        break;
    case 8: // Burning mine
        p.box(0, 90, W, H, Stone); p.box(0, 84, W, 90, Dirt);
        for (int q = 0; q < 4; ++q) p.line(0, 128 + q * 46, W, 142 + q * 46 - (q & 1) * 28, 6, Coal);
        for (int y = 160; y < 300; y += 46) p.box(60, y, 580, y + 12, Empty);
        p.box(300, 60, 324, 310, Empty);
        p.box(286, 50, 292, 90, Wood); p.box(332, 50, 338, 90, Wood); p.box(280, 44, 344, 50, Wood);
        p.light(0, 120, 60, 300);
        break;
    case 9: // Lava meets sea
        p.box(0, 306, W, H, Stone);
        p.slope(0, 100, 330, 306, Stone); p.line(0, 100, 150, 194, 3, Wall);
        p.pour(0, 220, W, 306, SaltWater);
        p.spring(4, 80, 64, 82, Lava); p.spring(110, 142, 170, 144, Lava);
        p.palm(560, 0, 0); p.box(520, 214, 620, H, Stone); p.box(524, 208, 616, 214, Sand); p.palm(560, 58, 16);
        break;
    default: // Meteor strike
        p.box(0, 286, W, H, Stone); p.box(0, 278, W, 286, Dirt);
        for (int q = 0; q < 7; ++q) p.house(30 + q * 86, 278, 60, 40 + p.r(24), q & 1 ? Wood : Stone, Wood);
        p.disc(320, 50, 44, 44, Gravel); p.temper(270, 0, 370, 100, 1150);
        p.disc(320, 50, 20, 20, Lava);
        p.disc(120, 20, 9, 9, Lava); p.disc(520, 34, 12, 12, Lava);
        break;
    }
}

void cold(Pen &p, int k) noexcept
{
    switch (k)
    {
    case 0: // Snowy village
        p.hills(276, 5, Dirt, 10, 7);
        for (int q = 0; q < 5; ++q) { const int x = 60 + q * 116; p.box(x - 4, p.top(x + 30), x + 70, 300, Stone); p.house(x, p.top(x + 30), 66, 44, q & 1 ? Wood : Stone, Wood); }
        p.pine(24, 80, true); p.pine(158, 66, true); p.pine(390, 70, true); p.pine(616, 84, true);
        p.snowfall(0, W, 7);
        cloud(p, 160, 10, 42, Snow); cloud(p, 480, 16, 42, Snow);
        p.temper(0, 0, W, H, -5);
        break;
    case 1: // Igloo camp
        p.box(0, 280, W, H, Stone); p.box(0, 270, W, 280, Ice);
        igloo(p, 110, 270, 48); igloo(p, 236, 270, 34); igloo(p, 470, 270, 40); igloo(p, 572, 270, 30);
        p.temper(0, 0, W, H, -15);
        p.box(330, 266, 376, 280, Stone); fire_place(p, 352, 266);
        break;
    case 2: // Iceberg
        p.box(0, 306, W, H, Stone); p.box(0, 150, W, 306, SaltWater);
        for (int y = 70; y < 285; ++y)
        {
            const int a = y < 150 ? (y - 70) * 3 / 4 + 6 : y < 200 ? 66 + (y - 150) : 116 - (y - 200) * 4 / 3;
            p.box(430 - a + p.r(4), y, 430 + a * 5 / 6 + p.r(4), y + 1, Ice);
        }
        p.temper(0, 0, W, H, -6);
        p.box(50, 126, 210, 160, Metal); p.box(56, 126, 204, 154, Empty); p.box(50, 122, 210, 128, Metal);
        for (int x = 70; x < 190; x += 32) p.box(x, 92, x + 14, 122, Metal);
        p.box(60, 112, 200, 122, Wood);
        break;
    case 3: // Frozen lake
        p.box(0, 230, W, H, Stone);
        p.disc(320, 232, 270, 66, Water); p.box(40, 160, 600, 230, Empty); p.box(48, 228, 592, 240, Ice);
        p.temper(0, 236, W, H, 1); p.temper(0, 226, W, 240, -12);
        for (const int x : {20, 616}) p.pine(x, 90, true);
        p.house(290, 228, 50, 30, Wood, Wood);
        break;
    case 4: // Glacier
        p.box(0, 280, W, H, Stone);
        mountain(p, 90, 40, 300, 170, Stone); mountain(p, 560, 70, 300, 150, Stone);
        for (int x = 130; x < 500; ++x) { const int y = 130 + (x - 130) * 110 / 370 + (x / 23 % 2) * 5; p.pour(x, y, x + 1, 280, Ice); }
        p.snowfall(50, 480, 5);
        p.temper(0, 0, W, H, -14);
        break;
    case 5: // Ice palace
        p.box(0, 284, W, H, Stone); p.box(0, 276, W, 284, Ice);
        for (int q = 0; q < 5; ++q)
        {
            const int x = 130 + q * 86, h = q == 2 ? 170 : q & 1 ? 120 : 90;
            p.frame(x, 276 - h, x + 36, 276, 5, Ice); p.roof(x + 18, 276 - h - 50, 24, 50, Ice);
            for (int y = 276 - h + 16; y < 256; y += 28) p.box(x + 13, y, x + 23, y + 12, Glass);
        }
        for (int q = 0; q < 4; ++q) p.frame(166 + q * 86, 222, 216 + q * 86, 276, 5, Ice);
        p.box(300, 250, 324, 276, Empty);
        p.temper(0, 0, W, H, -16);
        break;
    case 6: // Snowmen
        p.hills(280, 5, Snow, 14, 2);
        for (const int x : {150, 320, 490}) { const int q = x == 320 ? 30 : 22; p.box(x - 14, p.top(x), x + 15, p.top(x) + 14, Ice); snowman(p, x, p.top(x) + 3, q); }
        p.pine(40, 100, true); p.pine(600, 110, true); p.pine(230, 60, true);
        p.temper(0, 0, W, H, -12);
        break;
    case 7: // Avalanche
        p.slope(0, 70, 420, 290, Stone); p.box(420, 290, W, H, Stone);
        for (int x = 0; x < 200; ++x) { const int y = p.top(x); p.box(x, y - 34, x + 1, y, Snow); }
        p.box(200, 130, 208, 180, Ice);
        for (int q = 0; q < 4; ++q) p.house(440 + q * 48, 290, 40, 30, Wood, Wood);
        p.pine(300, 40, true); p.pine(350, 46, true);
        p.temper(0, 0, W, 290, -10);
        break;
    case 8: // Ice cave
        p.box(0, 0, W, H, Ice);
        for (int q = 0; q < 7; ++q) p.disc(70 + q * 84, 170 + p.r(20), 76, 70 + p.r(24), Empty);
        for (int q = 0; q < 30; ++q)
        {
            const int x = 16 + p.r(608); int y = 60;
            while (y < 200 && p.type(x, y) != Empty) ++y;
            if (y >= 170) continue; // rock all the way
            const int h = 14 + p.r(50);
            for (int a = 0; a < h; ++a) { const int b = (h - a) / 10; p.box(x - b, y + a - 3, x + b + 1, y + a - 2, Ice); }
        }
        p.pour(0, 230, W, 300, Water);
        p.temper(0, 0, W, H, -8); for (int y = 228; y < 300; ++y) for (int x = 0; x < W; ++x) if (p.type(x, y) == Water) p.temper(x, y, x + 1, y + 1, 1);
        break;
    default: // Nitrogen lab
        p.box(0, 290, W, H, Stone); p.box(0, 0, W, 8, Stone);
        for (int q = 0; q < 4; ++q)
        {
            const int x = 60 + q * 140;
            // The plug is metal: draw heat or acid on it, or just erase it.
            p.tank(x, 60, x + 90, 130, 5, Wall); p.box(x + 5, 70, x + 85, 125, LiquidN2);
            p.box(x + 40, 125, x + 50, 130, Glass); p.box(x + 38, 122, x + 52, 125, Wall);
            p.box(x + 40, 122, x + 50, 125, Glass);
            p.tank(x - 4, 250, x + 94, 290, 5, Glass); p.box(x + 1, 262, x + 89, 285, q & 1 ? SaltWater : Water);
            p.line(x + 45, 8, x + 45, 40, 1, Metal);
        }
        break;
    }
}
} // namespace grain::maps
