// Runs the game without a window: scripted input, timing, screenshots, checks.
// usage: shots OUT_DIR PART...
#include "../src/game.hpp"
#include "../src/canvas.hpp"
#include "../src/sim.hpp"
#include "../src/sound.hpp"
#include "../src/view.hpp"
#include <ctime>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#include <algorithm>
using namespace grain;
static std::vector<std::uint32_t> screen(screen_w * screen_rows);
static std::string dir;
static std::vector<double> times;
static void shot(const char *name)
{
    FILE *f = std::fopen((dir + "/" + name + ".ppm").c_str(), "wb");
    std::fprintf(f, "P6\n1920 1080\n255\n");
    std::vector<unsigned char> rgb(1920 * 1080 * 3);
    for (int i = 0; i < 1920 * 1080; ++i) std::memcpy(&rgb[i * 3], &screen[i], 3);
    std::fwrite(rgb.data(), 1, rgb.size(), f);
    std::fclose(f);
}
// Time this thread was really running, so other programs disturb it less.
static double cpu() { timespec t; clock_gettime(CLOCK_THREAD_CPUTIME_ID, &t); return t.tv_sec * 1e3 + t.tv_nsec / 1e6; }
static void run(const Pad &p, int n)
{
    Feedback fb;
    for (int k = 0; k < n; ++k)
    {
        const double t = cpu();
        frame(p, 1 / 60.0, screen.data(), fb);
        times.push_back(cpu() - t);
        short a[1600]; sound::render(a, 800);
    }
}
static void tap(std::uint32_t b) { Pad p; p.held = b; run(p, 1); run(Pad{}, 2); }
static void report(const char *what)
{
    std::sort(times.begin(), times.end());
    if (times.empty()) return;
    std::printf("%-14s median %.2f  p99 %.2f  max %.2f ms  grains %d\n", what, times[times.size() / 2], times[times.size() * 99 / 100], times.back(), world().grains);
    times.clear();
}
static int count(int type) { int n = 0; for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) n += world().cells[at(x, y)].type == type; return n; }

static int failed = 0;
static void fresh() { times.clear(); }
static void garden()
{
    run(Pad{}, 30); shot("garden0"); run(Pad{}, 1000); shot("garden1"); report("garden");
    Feedback fb;
    for (int k = 0; k < 90; ++k) { Pad p; p.touch[0] = {true, 1, 0.2f + k * 0.006f, 0.25f}; p.touch[1] = {true, 2, 0.8f, 0.2f + k * 0.002f}; frame(p, 1 / 60.0, screen.data(), fb); }
    shot("fingers"); const int drawn = count(Sand); run(Pad{}, 5); tap(b_l3); shot("undone");
    std::printf("undo: sand %d -> %d\n", drawn, count(Sand));
    if (count(Sand) >= drawn) failed = 1;
}
static void scene(int s)
{
    const char *names[] = {"garden", "volcano", "hourglass", "demolition", "fireworks", "power"};
    load_scene(world(), s);
    run(Pad{}, 20); shot((std::string(names[s]) + "0").c_str());
    if (s == 1) { run(Pad{}, 200); shot("volcano_calm"); lightning(world(), 320, 0); }
    if (s == 3) paint(world(), 13, 278, 4, Fire, 1, false);
    if (s == 4) paint(world(), 21, 268, 4, Fire, 1, false);
    for (int k = 1; k <= 4; ++k) { run(Pad{}, s == 2 ? 200 : 110); shot((std::string(names[s]) + "_" + std::to_string(k)).c_str()); }
    report(names[s]);
    if (s == 3)
    {
        for (int k = 0; k < 900; ++k) step(world());
        run(Pad{}, 1); shot("demolition_end");
        int standing = 0;
        for (int y = 0; y < 250; ++y) for (int x = 0; x < W; ++x) standing += world().cells[at(x, y)].type != Empty && elements[world().cells[at(x, y)].type].kind == Kind::Solid;
        std::printf("solids still up: %d\n", standing);
        if (standing > 200) failed = 1;
    }
}
static void ui()
{
    run(Pad{}, 5);
    tap(b_triangle); shot("palette"); tap(b_circle); tap(b_options); shot("menu");
    for (int k = 0; k < 3; ++k) tap(b_down);
    tap(b_cross); tap(b_cross); // save to the first slot
    tap(b_options);
    for (int k = 0; k < 3; ++k) tap(b_down);
    tap(b_cross); shot("save"); tap(b_circle);
    for (int k = 0; k < 7; ++k) tap(b_down);
    tap(b_cross); shot("help"); tap(b_options);
    const int before = count(Dirt); clear(world());
    tap(b_options); for (int k = 0; k < 4; ++k) tap(b_down);
    tap(b_cross); shot("load"); tap(b_cross);
    if (before == 0 || before != count(Dirt)) failed = 1;
    std::printf("save and load: dirt %d -> %d\n", before, count(Dirt));
}
static void chaos()
{
    // The whole world full of moving things.
    clear(world());
    for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) if (std::rand() % 10 < 8) { const int t[] = {Sand, Water, Oil, Fire, Lava, Steam}; put(world(), x, y, t[std::rand() % 6]); }
    run(Pad{}, 150); shot("chaos"); report("chaos");
}
static void c4()
{
    clear(world()); fill(world(), 100, 100, 540, 300, C4); paint(world(), 320, 100, 3, Fire, 1, false);
    run(Pad{}, 150); shot("c4"); report("c4 block");
}
static void keep_all()
{
    clear(world()); fill(world(), 0, 160, W, H, Water); run(Pad{}, 150); report("water");
    if (count(Water) != W * (H - 160)) failed = 1;
    std::printf("water kept: %d of %d\n", count(Water), W * (H - 160));
    clear(world()); fill(world(), 200, 0, 440, 100, Sand); run(Pad{}, 400); shot("pile");
    if (count(Sand) != 240 * 100) failed = 1;
    std::printf("sand kept: %d of %d\n", count(Sand), 240 * 100);
    fresh();
}
// Every pair of elements together, to find crashes and escapes from the border.
static int pairs(int part, int parts)
{
    for (int a = 1 + part; a < TypeCount; a += parts)
    {
        clear(world());
        for (int b = 1; b < TypeCount; ++b)
        {
            const int x = b % 20 * 32, y = b / 20 * 100;
            fill(world(), x, y + 20, x + 30, y + 70, (b & 1) ? b : a);
            fill(world(), x, y + 70, x + 30, y + 90, (b & 1) ? a : b);
        }
        for (int k = 0; k < 150; ++k) step(world());
    }
    int bad = 0;
    for (int x = 0; x < S; ++x) bad += world().cells[x].type != Wall || world().cells[(H + 1) * S + x].type != Wall;
    for (int y = 0; y < H + 2; ++y) bad += world().cells[y * S].type != Wall || world().cells[y * S + S - 1].type != Wall;
    std::printf("pairs %d/%d, broken border cells: %d\n", part, parts, bad);
    return bad;
}
// Where the time goes, one thread: PART "time".
static void timing_parts()
{
    static View v;
    for (int s = 0; s < scene_count; ++s)
    {
        load_scene(world(), s);
        std::vector<double> a, b, c;
        for (int k = 0; k < 150; ++k)
        {
            const double t0 = cpu(); step(world());
            const double t1 = cpu(); shade(v, world());
            const double t2 = cpu(); enlarge(v, screen.data(), 0, 0);
            a.push_back(t1 - t0); b.push_back(t2 - t1); c.push_back(cpu() - t2);
        }
        const auto mid = [](std::vector<double> &x) { std::sort(x.begin(), x.end()); return x[x.size() / 2]; };
        std::printf("%-12s step %.2f  shade (its share) %.2f  enlarge (its share) %.2f ms\n", scene_names[s], mid(a), mid(b), mid(c));
    }
}
int main(int argc, char **argv)
{
    // PART: garden ui chaos c4 keep, a scene number 1-5, or pairs:K/N. Parts share nothing,
    // so they can run at once, each with its own OUT_DIR (saves go there too).
    dir = argc > 1 ? argv[1] : ".";
    start(std::calloc(1, memory_size()), dir.c_str());
    int bad = 0;
    for (int k = 2; k < argc; ++k)
    {
        const std::string part = argv[k];
        int i = 0, n = 1;
        if (part == "garden") garden();
        else if (part == "ui") ui();
        else if (part == "time") timing_parts();
        else if (part == "chaos") chaos();
        else if (part == "c4") c4();
        else if (part == "keep") keep_all();
        else if (std::sscanf(part.c_str(), "pairs:%d/%d", &i, &n) == 2) bad += pairs(i, n);
        else scene(std::atoi(part.c_str()));
    }
    return bad != 0 || failed != 0;
}
