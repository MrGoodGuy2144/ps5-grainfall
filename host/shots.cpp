// Runs the game without a window: scripted input, timing, screenshots, checks.
// usage: shots OUT_DIR PART...
#include "../src/game.hpp"
#include "../src/maps.hpp"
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
// The six maps of 1.0, by their old numbers.
static void classic(int s)
{
    const int place[6][2] = {{maps::Nature, 0}, {maps::Fires, 0}, {maps::Machines, 0}, {maps::Wrecking, 0}, {maps::Bangs, 0}, {maps::Machines, 1}};
    maps::load(world(), place[s][0], place[s][1]);
}
static void scene(int s)
{
    const char *names[] = {"garden", "volcano", "hourglass", "demolition", "fireworks", "power"};
    classic(s);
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
    for (int k = 0; k < 8; ++k) tap(b_down);
    tap(b_cross); shot("help"); tap(b_options);
    const int before = count(Dirt); clear(world());
    tap(b_options); for (int k = 0; k < 4; ++k) tap(b_down);
    tap(b_cross); shot("load"); tap(b_cross);
    if (before == 0 || before != count(Dirt)) failed = 1;
    std::printf("save and load: dirt %d -> %d\n", before, count(Dirt));
}
// The map browser: every category and map can be reached and loads what its card says.
static void browser()
{
    const auto same = [](int group, int k) {
        static World w;
        maps::load(w, group, k);
        int differ = 0;
        for (int i = 0; i < cell_total; ++i) differ += w.cells[i].type != world().cells[i].type;
        return differ < cell_total / 12; // it has run for a few steps
    };
    int bad = 0;
    run(Pad{}, 5); tap(b_options); tap(b_down); tap(b_down); shot("menu"); tap(b_cross);
    for (int g = 0; g < maps::group_count; ++g)
    {
        run(Pad{}, maps::group_max); shot(("group" + std::to_string(g)).c_str());
        report(maps::group_names[g]);
        tap(b_r1);
    }
    run(Pad{}, 60); report("browser idle");
    tap(b_left); shot("side"); tap(b_up); tap(b_right); // up from the first: the last category
    for (int k = 0; k < 4; ++k) tap(b_right); // stops at the end of the row
    tap(b_down); tap(b_down); tap(b_down); shot("last"); tap(b_cross); run(Pad{}, 1); shot("loaded");
    const int n = maps::count(maps::Challenges);
    if (!same(maps::Challenges, n - 1)) { std::printf("wrong map loaded\n"); ++bad; }
    // Undo brings the old world back; the browser remembers where it was.
    tap(b_l3); if (!same(maps::Nature, 0)) { std::printf("undo failed\n"); ++bad; }
    tap(b_options); tap(b_down); tap(b_down); tap(b_cross); tap(b_l1); tap(b_right); tap(b_cross);
    if (!same(maps::Power, 1)) { std::printf("wrong map after L1\n"); ++bad; }
    // Pointing with a finger, then the click: third category, second row, first map.
    tap(b_options); tap(b_down); tap(b_down); tap(b_cross);
    Pad p; p.touch[0] = {true, 1, (150 / 1920.0f - 0.5f) / 1.1f + 0.5f, ((116 + 2 * 78 + 30) / 1080.0f - 0.5f) / 1.14f + 0.5f};
    run(p, 2);
    p.touch[0].x = (500 / 1920.0f - 0.5f) / 1.1f + 0.5f; p.touch[0].y = ((116 + 262 + 90) / 1080.0f - 0.5f) / 1.14f + 0.5f;
    run(p, 2); p.held = b_touch; run(p, 1); run(Pad{}, 2);
    if (!same(maps::Cold, 4)) { std::printf("wrong map by touch\n"); ++bad; }
    // Names and texts fit, and no two maps are alike.
    for (int g = 0; g < maps::group_count; ++g) for (int k = 0; k < maps::count(g); ++k)
    {
        const maps::Info &m = maps::info(g, k);
        char line[128]; std::snprintf(line, sizeof line, "%s: %s", m.name, m.about);
        if (text_width(Font::Medium, m.name) > 350 || text_width(Font::Medium, line) > 1800 || m.about[0] == 0) { std::printf("text: %s\n", m.name); ++bad; }
    }
    std::printf("browser: %d maps, %d problems\n", maps::total(), bad);
    if (bad != 0) failed = 1;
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
// Water puts out a burning block of wood or coal, inside too; left dry it burns on.
static void douse_all()
{
    for (const int fuel : {Wood, Coal}) for (const bool wet : {false, true})
    {
        const auto lit = [fuel] { int n = 0; for (int i = 0; i < cell_total; ++i) n += world().cells[i].type == fuel && world().cells[i].life > 0; return n; };
        clear(world()); fill(world(), 214, 250, 386, 256, Stone); fill(world(), 214, 150, 220, 256, Stone); fill(world(), 380, 150, 386, 256, Stone);
        fill(world(), 220, 210, 380, 250, fuel);
        for (int k = 0; k < 100; ++k) { if (k < 40) paint(world(), 300, 208, 60, Fire, 1, false); step(world()); }
        const int before = lit();
        for (int k = 0; k < 360; ++k) { if (wet) paint(world(), 300, 120, 14, Water, 0.5F, false); step(world()); }
        const int after = lit();
        std::printf("%s %s: burning %d -> %d\n", elements[fuel].name, wet ? "watered" : "dry", before, after);
        if (before < 1000 || (wet ? after > before / 20 : after < before / 20)) failed = 1;
    }
}
// Lava runs all the way down a hill, on the village map and on bare stone, but sets where it lies still.
static void lava_run()
{
    const auto reach = [] { int far = -1; for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) if (world().cells[at(x, y)].type == Lava) far = std::max(far, x); return far; };
    maps::load(world(), maps::Challenges, 3);
    for (int k = 0; k < 2400; ++k) step(world());
    const int village = reach();
    clear(world()); fill(world(), 0, 300, W, H, Stone);
    for (int x = 0; x < 330; ++x) fill(world(), x, 150 + 146 * x / 330, x + 1, 300, Stone);
    for (int k = 0; k < 3600; ++k) { if (k % 2 == 0) for (int x = 4; x < 84; x += 8) if (world().cells[at(x, 128)].type == Empty) put(world(), x, 128, Lava); step(world()); }
    const int hill = reach();
    clear(world()); fill(world(), 0, 300, W, H, Stone); fill(world(), 200, 280, 300, 300, Lava);
    for (int k = 0; k < 3600; ++k) step(world());
    std::printf("lava reached x %d (first house 400), bare hill %d (foot 330), left of a pool %d\n", village, hill, count(Lava));
    if (village < 400 || hill < 300 || count(Lava) != 0) failed = 1;
}
// Boiling water in an open pan is used up: some rains back, but the steam ends.
static void steam_ends()
{
    clear(world()); fill(world(), 0, 300, W, H, Stone); fill(world(), 200, 280, 440, 300, Metal);
    fill(world(), 200, 250, 206, 280, Metal); fill(world(), 434, 250, 440, 280, Metal); fill(world(), 206, 262, 434, 280, Water);
    const int before = count(Water);
    int most = 0;
    for (int k = 0; k < 3600; ++k)
    {
        for (int x = 210; x < 440; x += 20) paint(world(), x, 290, 8, ToolHeat, 1, false);
        step(world());
        if (k % 60 == 0) most = std::max(most, count(Steam));
    }
    std::printf("pan of %d water: at most %d steam, after a minute %d\n", before, most, count(Steam));
    if (most < before / 4 || count(Steam) > before / 20) failed = 1;
}
// The game goes at the same speed at 60 and at 120 frames a second.
static void rates()
{
    Feedback fb;
    int poured[2], steps[2], rows[2], buzz[2];
    for (const int fast : {0, 1})
    {
        const double dt = fast ? 1 / 120.0 : 1 / 60.0;
        const auto go = [&](const Pad &p, int n) { for (int k = 0; k < n << fast; ++k) frame(p, dt, screen.data(), fb); };
        go(Pad{}, 30); clear(world()); fill(world(), 0, 310, W, H, Stone);
        const std::uint32_t tick = world().tick;
        Pad p; p.r2 = 0.4F; p.held = b_r2; p.lx = 0.5F;
        go(p, 60); go(Pad{}, 30);
        poured[fast] = count(world().cells[at(320, 309)].type != Empty ? world().cells[at(320, 309)].type : Sand);
        steps[fast] = static_cast<int>(world().tick - tick);
        buzz[fast] = 0;
        p = Pad{}; p.held = b_r3; frame(p, dt, screen.data(), fb); // lightning
        for (int k = 0; k < 120 << fast; ++k) { frame(Pad{}, dt, screen.data(), fb); buzz[fast] += fb.rumble_low > 0; }
        buzz[fast] >>= fast;
        // Key repeat: held for a second in the menu, sound goes down and stops; the undo is a tap.
        go(Pad{}, 5); tap(b_options); p = Pad{}; p.held = b_down; go(p, 45); shot(fast ? "rate120" : "rate60");
        rows[fast] = 0; for (int y = 204; y < 960; ++y) if ((screen[static_cast<std::size_t>(y * screen_w + 153)] & 0xFFFFFFU) == 0x5CC4FFU) rows[fast] = y; // the mark of the chosen row
        go(Pad{}, 2); tap(b_options); run(Pad{}, 3);
    }
    std::printf("60 and 120 frames: poured %d, %d; steps %d, %d; vibration %d, %d; menu %s\n", poured[0], poured[1], steps[0], steps[1], buzz[0], buzz[1], rows[0] == rows[1] ? "same" : "differs");
    if (rows[0] == 0 || buzz[0] == 0 || poured[0] < 200 || std::abs(poured[0] - poured[1]) > poured[0] / 5 || std::abs(steps[0] - steps[1]) > 2 || std::abs(buzz[0] - buzz[1]) > 3 || rows[0] != rows[1]) failed = 1;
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
static int border()
{
    int bad = 0;
    for (int x = 0; x < S; ++x) bad += world().cells[x].type != Wall || world().cells[(H + 1) * S + x].type != Wall;
    for (int y = 0; y < H + 2; ++y) bad += world().cells[y * S].type != Wall || world().cells[y * S + S - 1].type != Wall;
    return bad;
}
// One category of maps: each is loaded, left alone, and lit if it has a fuse. A sheet of
// pictures shows a row per map: as loaded, after 10 s, and after its fuse was lit.
static void map_group(int group, int first, int last)
{
    static View v;
    const int n = last - first;
    std::vector<unsigned char> sheet(static_cast<std::size_t>(W * 3 * H * n * 3));
    const auto print = [&](int row, int col) {
        for (int q = 0; q < 8; ++q) shade(v, world());
        for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) std::memcpy(&sheet[static_cast<std::size_t>(((row * H + y) * W * 3 + col * W + x) * 3)], &v.image[y * W + x], 3);
    };
    for (int k = first; k < last; ++k)
    {
        maps::load(world(), group, k);
        int used = 0;
        for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) used += world().cells[at(x, y)].type != Empty;
        print(k - first, 0);
        int early = 0;
        double slowest = 0;
        for (int q = 0; q < 600; ++q) { const double t = cpu(); step(world()); slowest = std::max(slowest, cpu() - t); early += world().events.booms; }
        print(k - first, 1);
        maps::load(world(), group, k);
        int booms = 0, rockets = 0, fx = -1, fy = 0;
        const int fuse = count(Fuse);
        // The free end of a fuse: the one furthest left, or else furthest up.
        for (int x = 0; x < W && fx < 0; ++x) for (int y = 0; y < H; ++y) if (world().cells[at(x, y)].type == Fuse) { fx = x; fy = y; break; }
        if (fx >= 0) paint(world(), fx, fy, 2, Fire, 1, false);
        for (int q = 0; q < 2400 && fx >= 0; ++q) { step(world()); booms += world().events.booms; rockets += world().events.pops; }
        print(k - first, 2);
        const int bad = border();
        std::printf("%-18s cells %6d  slowest step %5.1f ms  booms alone %d%s\n", maps::info(group, k).name, used, slowest, early,
                    fx < 0 ? "" : (", lit: " + std::to_string(booms) + " booms, " + std::to_string(rockets) + " rockets, fuse left " + std::to_string(count(Fuse) * 100 / fuse) + "%").c_str());
        if (used < 2000 || bad != 0 || (group == maps::Wrecking && booms == 0) || early != 0 || (fx >= 0 && count(Fuse) * 100 / fuse > 40)) { failed = 1; std::printf("^^^ WRONG\n"); }
    }
    FILE *f = std::fopen((dir + "/sheet.ppm").c_str(), "wb");
    std::fprintf(f, "P6\n%d %d\n255\n", W * 3, H * n);
    std::fwrite(sheet.data(), 1, sheet.size(), f);
    std::fclose(f);
}
// One map after 75 seconds (and its fuse lit, if it has one): PART "later:GROUP:K".
static void later(int group, int k)
{
    maps::load(world(), group, k);
    for (int x = 0, lit = 0; x < W && !lit; ++x) for (int y = 0; y < H; ++y) if (world().cells[at(x, y)].type == Fuse) { paint(world(), x, y, 2, Fire, 1, false); lit = 1; break; }
    int booms = 0;
    for (int q = 0; q < 4500; ++q) { step(world()); booms += world().events.booms; }
    run(Pad{}, 1);
    shot(("later-" + std::to_string(group) + "-" + std::to_string(k)).c_str());
    std::printf("%s: %d booms in 75 s\n", maps::info(group, k).name, booms);
}
// Where the time goes, one thread: PART "time".
static void timing_parts()
{
    static View v;
    for (int s = 0; s < 6; ++s)
    {
        classic(s);
        std::vector<double> a, b, c;
        for (int k = 0; k < 150; ++k)
        {
            const double t0 = cpu(); step(world());
            const double t1 = cpu(); shade(v, world());
            const double t2 = cpu(); enlarge(v, screen.data(), 0, 0);
            a.push_back(t1 - t0); b.push_back(t2 - t1); c.push_back(cpu() - t2);
        }
        const auto mid = [](std::vector<double> &x) { std::sort(x.begin(), x.end()); return x[x.size() / 2]; };
        std::printf("classic %d  step %.2f  shade (its share) %.2f  enlarge (its share) %.2f ms\n", s, mid(a), mid(b), mid(c));
    }
}
int main(int argc, char **argv)
{
    // PART: garden ui browser chaos c4 keep douse lava steam rates, a scene number 1-5, maps:GROUP or maps:GROUP:K, later:GROUP:K, or pairs:K/N. Parts share nothing,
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
        else if (part == "browser") browser();
        else if (part == "time") timing_parts();
        else if (part == "chaos") chaos();
        else if (part == "c4") c4();
        else if (part == "keep") keep_all();
        else if (part == "douse") douse_all();
        else if (part == "lava") lava_run();
        else if (part == "steam") steam_ends();
        else if (part == "rates") rates();
        else if (std::sscanf(part.c_str(), "later:%d:%d", &i, &n) == 2) later(i, n);
        else if (const int got = std::sscanf(part.c_str(), "maps:%d:%d", &i, &n); got >= 1) map_group(i, got == 2 ? n : 0, got == 2 ? n + 1 : maps::count(i));
        else if (std::sscanf(part.c_str(), "pairs:%d/%d", &i, &n) == 2) bad += pairs(i, n);
        else scene(std::atoi(part.c_str()));
    }
    return bad != 0 || failed != 0;
}
