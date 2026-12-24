// Grainfall - drawing.
// SPDX-License-Identifier: GPL-3.0-or-later
#include "canvas.hpp"

#include <cmath>

namespace grain
{
namespace
{
struct FontGlyph { std::uint32_t at; std::uint8_t w, h; std::int8_t x, y; std::uint8_t advance; };
#include "font_data.inc"

const FontGlyph &glyph(Font f, char c) noexcept
{
    const int k = c < 32 || c > 126 ? '?' - 32 : c - 32;
    return font_glyphs[static_cast<int>(f)][k];
}
// How much of a pixel lies inside a rounded box; negative d is inside.
float box(float x, float y, float w, float h, float r) noexcept
{
    const float qx = std::fabs(x) - w + r, qy = std::fabs(y) - h + r;
    const float ox = qx > 0 ? qx : 0, oy = qy > 0 ? qy : 0, in = qx > qy ? qx : qy;
    return std::sqrt(ox * ox + oy * oy) + (in < 0 ? in : 0) - r;
}
inline int cover(float d) noexcept
{
    const float a = 0.5F - d;
    return a <= 0 ? 0 : a >= 1 ? 256 : static_cast<int>(a * 256.0F);
}
} // namespace

void Canvas::blend(int x, int y, Rgb c, int alpha) noexcept
{
    if (x < 0 || y < 0 || x >= screen_w || y >= screen_h || alpha <= 0) return;
    std::uint32_t &p = px[y * screen_w + x];
    const int r = static_cast<int>(p & 255U), g = static_cast<int>(p >> 8 & 255U), b = static_cast<int>(p >> 16 & 255U);
    p = pack(r + (c.r - r) * alpha / 256, g + (c.g - g) * alpha / 256, b + (c.b - b) * alpha / 256);
}
void Canvas::rect(int x, int y, int w, int h, Rgb c, int alpha) noexcept
{
    const int x1 = x + w > screen_w ? screen_w : x + w, y1 = y + h > screen_h ? screen_h : y + h;
    x = x < 0 ? 0 : x;
    y = y < 0 ? 0 : y;
    const std::uint32_t solid = pack(c.r, c.g, c.b);
    if (alpha >= 256)
    {
        for (int j = y; j < y1; ++j)
            for (int i = x; i < x1; ++i) px[j * screen_w + i] = solid;
        return;
    }
    // Two channels at a time.
    const auto a = static_cast<std::uint32_t>(alpha), rest = 256U - a;
    const std::uint32_t rb = (solid & 0xFF00FFU) * a, gr = (solid >> 8 & 0xFFU) * a;
    for (int j = y; j < y1; ++j)
        for (int i = x; i < x1; ++i)
        {
            std::uint32_t &p = px[j * screen_w + i];
            p = 0xFF000000U | (((p & 0xFF00FFU) * rest + rb) >> 8 & 0xFF00FFU) | (((p >> 8 & 0xFFU) * rest + gr) & 0xFF00U);
        }
}
void Canvas::panel(int x, int y, int w, int h, int radius, Rgb c, int alpha) noexcept
{
    const float hw = static_cast<float>(w) * 0.5F, hh = static_cast<float>(h) * 0.5F;
    for (int j = 0; j < h; ++j)
        for (int i = 0; i < w; ++i)
        {
            const bool corner = (i < radius || i >= w - radius) && (j < radius || j >= h - radius);
            const int a = !corner ? 256 : cover(box(static_cast<float>(i) + 0.5F - hw, static_cast<float>(j) + 0.5F - hh, hw, hh, static_cast<float>(radius)));
            blend(x + i, y + j, c, alpha * a / 256);
        }
}
void Canvas::frame(int x, int y, int w, int h, int radius, int thick, Rgb c, int alpha) noexcept
{
    const float hw = static_cast<float>(w) * 0.5F, hh = static_cast<float>(h) * 0.5F;
    for (int j = 0; j < h; ++j)
        for (int i = 0; i < w; ++i)
        {
            if (i > radius + thick && i < w - radius - thick && j > thick + 1 && j < h - thick - 2) { i = w - radius - thick - 1; continue; }
            const float d = box(static_cast<float>(i) + 0.5F - hw, static_cast<float>(j) + 0.5F - hh, hw, hh, static_cast<float>(radius));
            blend(x + i, y + j, c, alpha * (cover(d) - cover(d + static_cast<float>(thick))) / 256);
        }
}
void Canvas::ring(float cx, float cy, float radius, float thick, Rgb c, int alpha) noexcept
{
    const float out = radius + thick;
    const int y0 = static_cast<int>(cy - out) - 1, y1 = static_cast<int>(cy + out) + 2;
    const int x0 = static_cast<int>(cx - out) - 1, x1 = static_cast<int>(cx + out) + 2;
    for (int y = y0; y < y1; ++y)
        for (int x = x0; x < x1; ++x)
        {
            const float dx = static_cast<float>(x) + 0.5F - cx, dy = static_cast<float>(y) + 0.5F - cy;
            const float d = std::fabs(std::sqrt(dx * dx + dy * dy) - radius) - thick * 0.5F;
            blend(x, y, c, alpha * cover(d) / 256);
        }
}
int text_width(Font f, const char *s) noexcept
{
    int w = 0;
    for (; *s != '\0'; ++s) w += glyph(f, *s).advance;
    return w;
}
int Canvas::text(int x, int y, Font f, const char *s, Rgb c, Align a, int alpha) noexcept
{
    if (a != Align::Left)
    {
        const int w = text_width(f, s);
        x -= a == Align::Centre ? w / 2 : w;
    }
    const int start = x;
    for (; *s != '\0'; ++s)
    {
        const FontGlyph &g = glyph(f, *s);
        const unsigned char *bits = font_bits + g.at;
        for (int j = 0; j < g.h; ++j)
            for (int i = 0; i < g.w; ++i, ++bits)
                if (*bits != 0) blend(x + g.x + i, y + g.y + j, c, *bits * alpha / 255);
        x += g.advance;
    }
    return x - start;
}
void Canvas::button(int x, int y, Glyph g) noexcept
{
    const float cx = static_cast<float>(x) + 17.0F, cy = static_cast<float>(y) + 17.0F;
    panel(x, y, 34, 34, 17, {52, 58, 78});
    constexpr Rgb tint[4] = {{130, 170, 255}, {255, 120, 120}, {240, 150, 220}, {110, 225, 180}};
    const Rgb c = tint[static_cast<int>(g)];
    if (g == Glyph::Circle) { ring(cx, cy, 8.5F, 2.6F, c, 256); return; }
    if (g == Glyph::Square) { frame(x + 9, y + 9, 16, 16, 1, 3, c); return; }
    const float s = 7.5F;
    for (int j = 5; j < 29; ++j)
        for (int i = 5; i < 29; ++i)
        {
            const float px_ = static_cast<float>(x + i) + 0.5F - cx, py = static_cast<float>(y + j) + 0.5F - cy;
            float d = 99.0F;
            const auto seg = [&](float ax, float ay, float bx, float by) {
                const float vx = bx - ax, vy = by - ay;
                float t = ((px_ - ax) * vx + (py - ay) * vy) / (vx * vx + vy * vy);
                t = t < 0 ? 0 : t > 1 ? 1 : t;
                const float ex = px_ - ax - vx * t, ey = py - ay - vy * t, e = std::sqrt(ex * ex + ey * ey) - 1.3F;
                if (e < d) d = e;
            };
            if (g == Glyph::Cross) { seg(-s, -s, s, s); seg(-s, s, s, -s); }
            else { seg(0, -9.5F, 8.7F, 5.5F); seg(8.7F, 5.5F, -8.7F, 5.5F); seg(-8.7F, 5.5F, 0, -9.5F); }
            blend(x + i, y + j, c, cover(d));
        }
}
int Canvas::key(int x, int y, const char *label) noexcept
{
    const int w = text_width(Font::Small, label) + 20;
    panel(x, y, w, 34, 9, {52, 58, 78});
    text(x + 10, y + 1, Font::Small, label, {226, 230, 240});
    return w;
}
} // namespace grain
