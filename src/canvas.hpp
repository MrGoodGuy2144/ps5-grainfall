// Grainfall - drawing on the 1920x1080 picture in ordinary memory.
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstdint>

namespace grain
{
constexpr int screen_w = 1920, screen_h = 1080;
constexpr int screen_rows = 1152; // the PS5's picture is stored in 128-row blocks

struct Rgb { std::uint8_t r, g, b; };
[[nodiscard]] constexpr std::uint32_t pack(int r, int g, int b) noexcept
{
    return 0xFF000000U | static_cast<std::uint32_t>(b) << 16 | static_cast<std::uint32_t>(g) << 8 |
           static_cast<std::uint32_t>(r);
}
enum class Font : std::uint8_t { Small, Medium, Large };
enum class Align : std::uint8_t { Left, Centre, Right };
enum class Glyph : std::uint8_t { Cross, Circle, Square, Triangle };

struct Canvas
{
    std::uint32_t *px;
    void blend(int x, int y, Rgb c, int alpha) noexcept; // alpha 0..256
    void rect(int x, int y, int w, int h, Rgb c, int alpha = 256) noexcept;
    void panel(int x, int y, int w, int h, int radius, Rgb c, int alpha = 256) noexcept;
    void frame(int x, int y, int w, int h, int radius, int thick, Rgb c, int alpha = 256) noexcept;
    void ring(float cx, float cy, float radius, float thick, Rgb c, int alpha) noexcept;
    int text(int x, int y, Font f, const char *s, Rgb c, Align a = Align::Left, int alpha = 256) noexcept;
    void button(int x, int y, Glyph g) noexcept;           // a face button, 34 px across
    int key(int x, int y, const char *label) noexcept;     // L1, R2...; returns its width
};
[[nodiscard]] int text_width(Font f, const char *s) noexcept;
} // namespace grain
