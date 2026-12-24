// Home-screen art, drawn by the game itself.
// usage: make_art SCE_SYS_DIR PREVIEW_DIR   (writes icon.ppm for magick, pic0.dds, pic1.dds)
#include "../src/canvas.hpp"
#include "../src/maps.hpp"
#include "../src/view.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
using namespace grain;
static World w; static View v;
// BC7 mode 6: one colour line for 4x4 pixels, 7-bit ends plus a shared low bit, 16 steps.
static void block(const std::uint8_t (&p)[16][3], std::uint64_t (&out)[2])
{
    constexpr int weight[16] = {0, 4, 9, 13, 17, 21, 26, 30, 34, 38, 43, 47, 51, 55, 60, 64};
    // The two pixels furthest apart are the ends: right for flat, pixelated art.
    int a = 0, b = 0, far = -1;
    for (int i = 0; i < 16; ++i) for (int j = i; j < 16; ++j)
    { int d = 0; for (int c = 0; c < 3; ++c) d += (p[i][c] - p[j][c]) * (p[i][c] - p[j][c]); if (d > far) { far = d; a = i; b = j; } }
    std::uint64_t lo[3], hi[3]; int idx[16];
    for (int c = 0; c < 3; ++c) { lo[c] = p[a][c] >> 1; hi[c] = p[b][c] >> 1; }
    for (int i = 0; i < 16; ++i)
    {
        int best = 1 << 30;
        for (int k = 0; k < 16; ++k)
        {
            int d = 0;
            for (int c = 0; c < 3; ++c) { const int l = int(lo[c]) * 2 + 1, h = int(hi[c]) * 2 + 1, q = ((64 - weight[k]) * l + weight[k] * h + 32) >> 6; d += (q - p[i][c]) * (q - p[i][c]); }
            if (d < best) { best = d; idx[i] = k; }
        }
    }
    if (idx[0] >= 8) { for (int c = 0; c < 3; ++c) std::swap(lo[c], hi[c]); for (int &i : idx) i = 15 - i; }
    out[0] = 64; int at_ = 7;
    for (int c = 0; c < 3; ++c) { out[0] |= lo[c] << at_ | hi[c] << (at_ + 7); at_ += 14; }
    out[0] |= 127ULL << 49 | 127ULL << 56 | 1ULL << 63;
    out[1] = 1ULL | std::uint64_t(idx[0]) << 1;
    for (int i = 1; i < 16; ++i) out[1] |= std::uint64_t(idx[i]) << (i * 4);
}
int main(int, char **argv)
{
    w.seed = 7; maps::load(w, 0, 0);
    for (int k = 0; k < 1500; ++k) step(w);
    // Sand pouring in, a fire on the right, fireworks overhead.
    const float burst[3][3] = {{470, 66, 3.1f}, {300, 52, 2.3f}, {575, 45, 2.0f}};
    for (int k = 0; k < 220; ++k)
    {
        paint(w, 408 + int(std::sin(k * 0.05) * 3), 4, 5, Sand, 0.35f, false);
        if (k > 90) paint(w, 560, 130 - 14, 3, Fire, 0.10f, false);
        if (k == 195) for (int b = 0; b < 3; ++b)
        {
            const std::uint8_t c[3][3] = {{255, 180, 70}, {90, 210, 255}, {240, 110, 230}};
            for (int q = 0; q < 260; ++q)
            {
                Flyer f{}; const float a = float(std::rand()) / RAND_MAX * 6.2832f, s = burst[b][2] * std::sqrt(0.2f + 0.8f * float(std::rand()) / RAND_MAX);
                f.x = burst[b][0]; f.y = burst[b][1]; f.vx = std::cos(a) * s; f.vy = std::sin(a) * s; f.life = 90; f.what = Flyer::Spark;
                const auto *h = c[q % 4 == 0 ? (b + 1) % 3 : b]; f.r = h[0]; f.g = h[1]; f.b = h[2];
                w.flyers[w.flyer_count++] = f;
            }
        }
        step(w); shade(v, w);
    }
    // 6 screen pixels a cell; the 40 rows above the world are sky.
    std::vector<std::uint32_t> big(3840 * 2160);
    for (int y = 0; y < 2160; ++y) for (int x = 0; x < 3840; ++x) { const int r = y / 6 - 40; big[y * 3840 + x] = v.image[(r < 0 ? 0 : r) * W + x / 6]; }
    std::uint32_t head[37] = {};
    std::memcpy(head, "DDS ", 4);
    head[1] = 124; head[2] = 0x81007; head[3] = 2160; head[4] = 3840; head[5] = 3840 * 2160; head[7] = 1;
    head[19] = 32; head[20] = 4; std::memcpy(&head[21], "DX10", 4); head[27] = 0x1000;
    head[32] = 98; head[33] = 3; head[35] = 1;
    std::vector<std::uint64_t> data; data.reserve(3840 * 2160 / 8);
    for (int y = 0; y < 2160; y += 4) for (int x = 0; x < 3840; x += 4)
    {
        std::uint8_t p[16][3]; std::uint64_t o[2];
        for (int k = 0; k < 16; ++k) { const auto c = big[(y + k / 4) * 3840 + x + k % 4]; p[k][0] = c; p[k][1] = c >> 8; p[k][2] = c >> 16; }
        block(p, o); data.push_back(o[0]); data.push_back(o[1]);
    }
    for (const char *n : {"/pic0.dds", "/pic1.dds"})
    { FILE *f = std::fopen((std::string(argv[1]) + n).c_str(), "wb"); std::fwrite(head, 1, 148, f); std::fwrite(data.data(), 8, data.size(), f); std::fclose(f); }
    // The icon: a 128-cell square round the spring, the pond and the sand.
    const auto save = [&](const char *n, int x0, int y0, int cw, int ch) {
        FILE *f = std::fopen((std::string(argv[2]) + n).c_str(), "wb"); std::fprintf(f, "P6\n%d %d\n255\n", cw, ch);
        for (int y = 0; y < ch; ++y) for (int x = 0; x < cw; ++x) std::fwrite(&v.image[(y0 + y) * W + x0 + x], 1, 3, f);
        std::fclose(f); };
    save("/icon.ppm", 330, 20, 256, 256); save("/all.ppm", 0, 0, W, H);
}
