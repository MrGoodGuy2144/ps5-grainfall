// Grainfall - the game: controls, menus and the frame.
// SPDX-License-Identifier: GPL-3.0-or-later
#include "game.hpp"

#include "canvas.hpp"
#include "jobs.hpp"
#include "maps.hpp"
#include "sim.hpp"
#include "sound.hpp"
#include "store.hpp"
#include "view.hpp"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <initializer_list>

namespace grain
{
namespace
{
constexpr int undo_max = 5;
constexpr int bar_y = H * 3; // the world is 960 rows high, the bar takes the last 120
constexpr Rgb ink{228, 232, 242}, dim{142, 150, 172}, back{16, 18, 28}, card{30, 34, 50}, card_hi{54, 62, 92}, accent{255, 196, 92};

enum class Page { Play, Palette, Menu, Maps, Save, Load, Help };
enum MenuRow { m_resume, m_new, m_maps, m_save, m_load, m_speed, m_touch, m_volume, m_rumble, m_fps, m_fast, m_help, m_count };
constexpr char menu_names[m_count][20] = {"Resume", "New empty world", "Maps", "Save", "Load", "Speed",
                                          "Touchpad", "Sound", "Vibration", "Show frame rate", "120 frames a second", "Controls"};
constexpr char speed_names[4][8] = {"1/4", "1/2", "Normal", "2x"};
constexpr double speeds[4] = {0.25, 0.5, 1.0, 2.0};

// The map browser: categories on the left, a grid of pictures.
constexpr int maps_wide = 4, map_x = 352, map_y = 116, map_step_x = 384, map_step_y = 262, group_step_y = 78;
constexpr int shot_w = W / 2, shot_h = H / 2;

struct Stroke { bool on = false; float x = 0, y = 0; int id = 0; };

struct Game
{
    World world;
    View view;
    Cell undo[undo_max][cell_total];
    store::Thumb thumbs[store::slots + 1];
    bool has[store::slots + 1];

    int undo_count, undo_next;
    Page page;
    int category, item[category_count]; // the chosen item in each category
    int radius;
    bool square, paused;
    int speed;
    float cx, cy; // cursor, in cells
    Stroke stroke, touch[2];
    // Everything that counts frames goes by beats, 60 a second on any screen.
    bool beat;
    double beat_owed;
    int hz;       // of the screen
    int idle;     // beats since the controls were last used
    bool drawing; // something was drawn in this frame
    bool snapped; // the world was kept for undo at the start of this stroke
    std::uint32_t before;
    int repeat;
    int row, pal_row, pal_col;
    int map_group, map_item;
    bool map_side;             // choosing a category
    World map_world;           // where the pictures are made, one a frame
    View map_view;
    std::uint32_t shots[maps::group_max][shot_w * shot_h];
    int maps_key; // what the browser last drew; 0: something else is on the screen
    int shots_group, shots_done; // the category they are of, plus one; how many are ready
    int confirm; // save slot waiting for a second press, or -1
    char message[128];
    int message_frames;
    double owed; // simulation time not yet run
    bool stepped; // the world moved in this frame
    float shake, rumble;
    std::uint32_t saved_tick;
    float autosave_in;
    float fps, work_ms;
    int palette_touch;
    std::uint32_t frames;
    std::uint32_t bar[screen_w * (screen_h - H * 3)]; // the bar as last drawn
    int bar_key;
    store::Settings set;
};
Game *g = nullptr;

int current() noexcept { return categories[g->category][g->item[g->category]]; }
const char *item_name(int t) noexcept { return t >= ToolHeat ? tools[t - ToolHeat].name : elements[t].name; }
const char *item_about(int t) noexcept { return t >= ToolHeat ? tools[t - ToolHeat].about : elements[t].about; }
int items_in(int c) noexcept
{
    int n = 0;
    while (n < category_max && categories[c][n] != 0) ++n;
    return n;
}
void say(const char *text) noexcept
{
    std::snprintf(g->message, sizeof g->message, "%s", text);
    g->message_frames = 150;
}
void keep() noexcept
{
    std::memcpy(g->undo[g->undo_next], g->world.cells, sizeof g->world.cells);
    g->undo_next = (g->undo_next + 1) % undo_max;
    if (g->undo_count < undo_max) ++g->undo_count;
}
void undo() noexcept
{
    if (g->undo_count == 0) { say("Nothing to undo"); return; }
    --g->undo_count;
    g->undo_next = (g->undo_next + undo_max - 1) % undo_max;
    std::memcpy(g->world.cells, g->undo[g->undo_next], sizeof g->world.cells);
    g->world.flyer_count = 0;
    std::memset(g->world.blast, 0, sizeof g->world.blast);
    say("Undone");
}
void autosave() noexcept
{
    g->autosave_in = 90.0F;
    if (g->world.tick == g->saved_tick && g->frames > 2) return;
    g->saved_tick = g->world.tick;
    (void)store::save(store::slots, g->world, g->view.image);
}
void look_at_slots() noexcept
{
    for (int k = 0; k <= store::slots; ++k) g->has[k] = store::thumb(k, g->thumbs[k]);
}
void click(float strength = 1.0F) noexcept { sound::event(sound::Click, strength, 0.0F); }

void select(int type) noexcept
{
    for (int c = 0; c < category_count; ++c)
        for (int k = 0; k < items_in(c); ++k)
            if (categories[c][k] == type) { g->category = c; g->item[c] = k; return; }
}

void stroke_to(Stroke &s, float x, float y, int type, float density) noexcept
{
    if (!s.on) { s = {true, x, y, s.id}; }
    if (!g->snapped) { keep(); g->snapped = true; }
    const float dx = x - s.x, dy = y - s.y, far = std::sqrt(dx * dx + dy * dy);
    const float gap = g->radius > 3 ? static_cast<float>(g->radius) * 0.5F : 1.0F;
    const int n = static_cast<int>(far / gap) + 1;
    // The same amount of sand whether the hand moves fast or not.
    for (int k = 1; k <= n; ++k)
    {
        const float t = static_cast<float>(k) / static_cast<float>(n);
        paint(g->world, static_cast<int>(s.x + dx * t), static_cast<int>(s.y + dy * t), g->radius, type, density, g->square);
    }
    s.x = x;
    s.y = y;
}

bool pressed(const Pad &p, std::uint32_t b) noexcept { return (p.held & ~g->before & b) != 0; }

// Directions with key repeat, from the d-pad or the left stick.
std::uint32_t steps(const Pad &p, bool with_stick) noexcept
{
    std::uint32_t d = p.held & (b_up | b_down | b_left | b_right);
    if (with_stick && d == 0)
    {
        if (p.ly < -0.6F) d = b_up;
        else if (p.ly > 0.6F) d = b_down;
        else if (p.lx < -0.6F) d = b_left;
        else if (p.lx > 0.6F) d = b_right;
    }
    if (d == 0) { g->repeat = 0; return 0; }
    if (g->repeat > 0 && !g->beat) return 0;
    ++g->repeat;
    if (g->repeat == 1 || (g->repeat > 20 && g->repeat % 4 == 0)) return d;
    return 0;
}

void pick() noexcept
{
    const Cell &c = g->world.cells[at(static_cast<int>(g->cx), static_cast<int>(g->cy))];
    int t = c.type;
    if (t == Empty) { say("Nothing to pick here"); return; }
    if (t == MoltenGlass) t = Glass;
    if (t == MoltenMetal || t == Scrap) t = Metal;
    if (t == Flower) t = Seed;
    select(t);
    click();
    say(item_name(t));
}

void play(const Pad &p, float dt) noexcept
{
    const std::uint32_t d = steps(p, false);
    if (d & (b_left | b_right))
    {
        const int n = items_in(g->category);
        int &i = g->item[g->category];
        i = (i + ((d & b_right) ? 1 : n - 1)) % n;
        click(0.6F);
    }
    if (d & (b_up | b_down))
    {
        const int by = g->radius >= 12 ? 2 : 1;
        g->radius += (d & b_up) ? by : -by;
        g->radius = g->radius < 0 ? 0 : g->radius > 40 ? 40 : g->radius;
    }
    if (pressed(p, b_l1 | b_r1))
    {
        g->category = (g->category + (pressed(p, b_r1) ? 1 : category_count - 1)) % category_count;
        click();
    }
    if (pressed(p, b_triangle))
    {
        g->page = Page::Palette;
        g->pal_row = g->category;
        g->pal_col = g->item[g->category];
        g->stroke.on = g->touch[0].on = g->touch[1].on = false;
        click();
        return;
    }
    if (pressed(p, b_options))
    {
        g->page = Page::Menu;
        g->row = 0;
        g->stroke.on = g->touch[0].on = g->touch[1].on = false;
        autosave();
        click();
        return;
    }
    if (pressed(p, b_square)) { g->paused = !g->paused; click(); }
    if (pressed(p, b_circle)) pick();
    if (pressed(p, b_l3)) undo();
    if (pressed(p, b_r3))
    {
        if (g->paused) { step(g->world); }
        else { keep(); lightning(g->world, static_cast<int>(g->cx), static_cast<int>(g->cy)); }
    }

    // The cursor: left stick, or mouse on a PC.
    const float push = std::sqrt(p.lx * p.lx + p.ly * p.ly);
    if (push > 0.0F)
    {
        const float speed = (40.0F + 330.0F * push * push) * dt;
        g->cx += p.lx / push * speed;
        g->cy += p.ly / push * speed;
    }
    if (p.mouse) { g->cx = p.mouse_x / 3.0F; g->cy = p.mouse_y / 3.0F; }

    // Drawing with a button at the cursor.
    const int type = current();
    const bool erase = (p.held & b_l2) != 0 || p.l2 > 0.15F;
    const bool trigger = p.r2 > 0.05F || (p.held & b_r2) != 0;
    const bool pad_click = !g->set.touch_draws && (p.held & b_touch) != 0;
    const bool draw = erase || trigger || pad_click || (p.held & b_cross) != 0;
    bool drawing = false;
    const auto use = [&](Stroke &s, float x, float y, float density, bool rub) {
        if (!rub && type == ToolLightning)
        {
            if (!s.on || (g->beat && g->frames % 9 == 0))
            {
                if (!g->snapped) { keep(); g->snapped = true; }
                lightning(g->world, static_cast<int>(x), static_cast<int>(y));
            }
            s.on = true;
        }
        // Loose things and tools add up, so they go by the beat; the rest follows the hand at once.
        else if (g->beat || !s.on || rub || (type < ToolHeat && elements[type].kind == Kind::Solid))
            stroke_to(s, x, y, rub ? static_cast<int>(ToolErase) : type, density);
        drawing = true;
    };

    // Fingers. The outer edge of the pad is hard to reach, so the picture is a bit larger.
    for (int k = 0; k < 2; ++k)
    {
        const Touch &t = p.touch[k];
        Stroke &s = g->touch[k];
        if (!t.down) { s.on = false; if (k == 0) g->palette_touch = 0; continue; }
        if (g->palette_touch == 1) continue; // still down from choosing in the palette
        float x = (t.x - 0.5F) * 1.10F + 0.5F, y = (t.y - 0.5F) * 1.14F + 0.5F;
        x = (x < 0 ? 0 : x > 0.999F ? 0.999F : x) * W;
        y = (y < 0 ? 0 : y > 0.999F ? 0.999F : y) * H;
        if (g->set.touch_draws)
        {
            if (s.on && s.id != t.id) s.on = false;
            s.id = t.id;
            use(s, x, y, 0.14F, erase);
            if (k == 0) { g->cx = x; g->cy = y; }
        }
        else if (k == 0)
        {
            // Like a laptop: the finger pushes the cursor.
            if (s.on && s.id == t.id) { g->cx += (x - s.x) * 0.8F; g->cy += (y - s.y) * 0.8F; }
            s = {true, x, y, t.id};
        }
    }
    g->cx = g->cx < 0 ? 0 : g->cx > W - 1 ? W - 1 : g->cx;
    g->cy = g->cy < 0 ? 0 : g->cy > H - 1 ? H - 1 : g->cy;
    if (draw && !(g->set.touch_draws && g->touch[0].on))
        use(g->stroke, g->cx, g->cy, trigger && p.r2 > 0.05F ? 0.02F + 0.5F * p.r2 * p.r2 : 0.14F, erase);
    else g->stroke.on = false;
    if (!drawing) g->snapped = false;
    g->drawing = drawing;

    if (g->beat && std::fabs(p.rx) + std::fabs(p.ry) > 0.1F)
        blow(g->world, g->cx, g->cy, 12 + g->radius, p.rx * 16.0F, p.ry * 16.0F);
}

void palette(const Pad &p) noexcept
{
    const std::uint32_t d = steps(p, true);
    if (d & b_up) g->pal_row = (g->pal_row + category_count - 1) % category_count;
    if (d & b_down) g->pal_row = (g->pal_row + 1) % category_count;
    const int n = items_in(g->pal_row);
    if (g->pal_col >= n) g->pal_col = n - 1;
    if (d & b_left) g->pal_col = (g->pal_col + n - 1) % n;
    if (d & b_right) g->pal_col = (g->pal_col + 1) % n;
    if (d != 0) sound::event(sound::Tick, 0.7F, 0.0F);
    float px = -1, py = -1;
    if (p.touch[0].down) { px = ((p.touch[0].x - 0.5F) * 1.1F + 0.5F) * screen_w; py = ((p.touch[0].y - 0.5F) * 1.14F + 0.5F) * screen_h; }
    else if (p.mouse) { px = p.mouse_x; py = p.mouse_y; }
    if (px >= 0)
    {
        const int r = (static_cast<int>(py) - 116) / 132, c = (static_cast<int>(px) - 236) / 180;
        if (r >= 0 && r < category_count && px >= 236 && py >= 116 && c >= 0 && c < items_in(r))
        {
            if (p.touch[0].down && (r != g->pal_row || c != g->pal_col)) sound::event(sound::Tick, 0.7F, 0.0F);
            g->pal_row = r;
            g->pal_col = c;
        }
    }
    if (pressed(p, b_cross | b_r2 | b_touch))
    {
        g->category = g->pal_row;
        g->item[g->category] = g->pal_col;
        g->page = Page::Play;
        click();
    }
    else if (pressed(p, b_circle | b_triangle | b_options)) { g->page = Page::Play; click(0.6F); }
}

void open(Page page, int row = 0) noexcept
{
    g->page = page;
    g->row = row;
    g->confirm = -1;
    if (page == Page::Save || page == Page::Load) look_at_slots();
}

void map_browser(const Pad &p) noexcept
{
    const std::uint32_t d = steps(p, true);
    const int group = g->map_group, item = g->map_item;
    const bool side = g->map_side;
    const int turn = pressed(p, b_r1) ? 1 : pressed(p, b_l1) ? -1 : !side ? 0 : (d & b_down) ? 1 : (d & b_up) ? -1 : 0;
    if (turn != 0)
    {
        g->map_group = (group + turn + maps::group_count) % maps::group_count;
        g->map_item = 0;
    }
    else if (side) { if (d & b_right) g->map_side = false; }
    else
    {
        const int n = maps::count(group);
        if (d & b_left) { if (item % maps_wide == 0) g->map_side = true; else --g->map_item; }
        if ((d & b_right) && item % maps_wide < maps_wide - 1 && item + 1 < n) ++g->map_item;
        if ((d & b_up) && item >= maps_wide) g->map_item -= maps_wide;
        // Down from above a gap goes to the last one.
        if ((d & b_down) && item / maps_wide < (n - 1) / maps_wide) g->map_item = item + maps_wide < n ? item + maps_wide : n - 1;
    }
    float px = -1, py = -1;
    if (p.touch[0].down) { px = ((p.touch[0].x - 0.5F) * 1.1F + 0.5F) * screen_w; py = ((p.touch[0].y - 0.5F) * 1.14F + 0.5F) * screen_h; }
    else if (p.mouse) { px = p.mouse_x; py = p.mouse_y; }
    if (px >= 0 && py >= map_y)
    {
        const int down = static_cast<int>(py) - map_y;
        if (px < map_x - 12)
        {
            if (const int c = down / group_step_y; c < maps::group_count)
            {
                g->map_side = true;
                if (c != g->map_group) { g->map_group = c; g->map_item = 0; }
            }
        }
        else if (px >= map_x)
        {
            const int c = (static_cast<int>(px) - map_x) / map_step_x, k = down / map_step_y * maps_wide + c;
            if (c < maps_wide && k < maps::count(g->map_group)) { g->map_side = false; g->map_item = k; }
        }
    }
    if (g->map_group != group || g->map_item != item || g->map_side != side) sound::event(sound::Tick, 0.7F, 0.0F);
    if (pressed(p, b_options)) { g->page = Page::Play; click(0.6F); }
    else if (pressed(p, b_circle)) { open(Page::Menu, m_maps); click(0.6F); }
    else if (pressed(p, b_cross | b_r2 | b_touch))
    {
        click();
        if (g->map_side) { g->map_side = false; return; }
        keep();
        maps::load(g->world, g->map_group, g->map_item);
        g->page = Page::Play;
        g->paused = false;
        g->owed = 0;
        const maps::Info &m = maps::info(g->map_group, g->map_item);
        std::snprintf(g->message, sizeof g->message, "%s: %s", m.name, m.about);
        g->message_frames = 360;
    }
}
// Makes the next missing picture of the category on show.
void map_pictures() noexcept
{
    if (g->shots_group != g->map_group + 1) { g->shots_group = g->map_group + 1; g->shots_done = 0; }
    if (g->shots_done >= maps::count(g->map_group)) return;
    maps::load(g->map_world, g->map_group, g->shots_done);
    std::memset(g->map_view.glow, 0, sizeof g->map_view.glow);
    for (int k = 0; k < 6; ++k) shade(g->map_view, g->map_world); // the glow builds up
    std::uint32_t *out = g->shots[g->shots_done++];
    for (int y = 0; y < shot_h; ++y)
        for (int x = 0; x < shot_w; ++x)
        {
            const std::uint32_t *in = &g->map_view.image[y * 2 * W + x * 2];
            const std::uint32_t four[4] = {in[0], in[1], in[W], in[W + 1]};
            int c[3] = {};
            for (const std::uint32_t v : four)
                for (int k = 0; k < 3; ++k) c[k] += static_cast<int>(v >> (k * 8) & 255U);
            out[y * shot_w + x] = pack(c[0] / 4, c[1] / 4, c[2] / 4);
        }
}

void menu(const Pad &p) noexcept
{
    const std::uint32_t d = steps(p, true);
    const bool ok = pressed(p, b_cross), cancel = pressed(p, b_circle);
    const bool grid = g->page == Page::Save || g->page == Page::Load;
    const int n = g->page == Page::Menu ? static_cast<int>(m_count) : g->page == Page::Save ? store::slots : g->page == Page::Load ? store::slots + 1 : 1;
    const int was = g->row;
    if (grid)
    {
        if (d & b_left) g->row = (g->row + n - 1) % n;
        if (d & b_right) g->row = (g->row + 1) % n;
        if ((d & b_up) && g->row >= 3) g->row -= 3;
        if ((d & b_down) && g->row + 3 < n) g->row += 3;
    }
    else
    {
        if (d & b_up) g->row = (g->row + n - 1) % n;
        if (d & b_down) g->row = (g->row + 1) % n;
    }
    if (g->row != was) { g->confirm = -1; sound::event(sound::Tick, 0.7F, 0.0F); }
    if (pressed(p, b_options)) { g->page = Page::Play; click(0.6F); return; }
    if (cancel)
    {
        click(0.6F);
        switch (g->page)
        {
        case Page::Save: open(Page::Menu, m_save); break;
        case Page::Load: open(Page::Menu, m_load); break;
        case Page::Help: open(Page::Menu, m_help); break;
        default: g->page = Page::Play; break;
        }
        return;
    }
    const auto fresh = [] { g->page = Page::Play; g->paused = false; g->owed = 0; };
    if (g->page == Page::Menu)
    {
        const int by = (d & b_right) ? 1 : (d & b_left) ? -1 : 0;
        const auto turn = [&](int &v, int count, bool wrap) {
            if (by == 0 && !ok) return false;
            const int next = v + (by != 0 ? by : 1);
            v = next >= count ? (wrap || ok ? 0 : count - 1) : next < 0 ? (wrap ? count - 1 : 0) : next;
            click(0.6F);
            return true;
        };
        bool changed = false;
        switch (g->row)
        {
        case m_speed: (void)turn(g->speed, 4, false); break;
        case m_touch: changed = turn(g->set.touch_draws, 2, true); break;
        case m_volume: changed = turn(g->set.volume, 11, false); break;
        case m_rumble: changed = turn(g->set.rumble, 2, true); break;
        case m_fps: changed = turn(g->set.show_fps, 2, true); break;
        case m_fast: changed = turn(g->set.fast, 2, true); break;
        default:
            if (!ok) break;
            click();
            if (g->row == m_resume) g->page = Page::Play;
            else if (g->row == m_new) { keep(); clear(g->world); fresh(); say("Empty world. L3 brings the old one back"); }
            else if (g->row == m_maps) { g->map_side = false; open(Page::Maps); }
            else if (g->row == m_save) open(Page::Save);
            else if (g->row == m_load) open(Page::Load);
            else open(Page::Help);
            break;
        }
        if (changed) { store::write(g->set); sound::volume(static_cast<float>(g->set.volume) / 10.0F); }
        return;
    }
    if (!ok) return;
    click();
    if (g->page == Page::Save)
    {
        if (g->has[g->row] && g->confirm != g->row) { g->confirm = g->row; return; }
        g->confirm = -1;
        if (store::save(g->row, g->world, g->view.image)) { g->page = Page::Play; say("Saved"); }
        else say("Could not save: no room or no access");
    }
    else if (g->page == Page::Load)
    {
        if (!g->has[g->row]) return;
        keep();
        if (store::load(g->row, g->world)) { fresh(); say("Loaded"); }
        else { --g->undo_count; g->undo_next = (g->undo_next + undo_max - 1) % undo_max; say("That file can't be read"); }
    }
    else open(Page::Menu, m_help);
}

// ---- drawing ----
void swatch(Canvas &c, int x, int y, int w, int h, int item) noexcept
{
    const Rgb k = item_colour(item);
    const bool flat = item >= ToolHeat || elements[item].kind == Kind::Solid;
    for (int j = 0; j < h; ++j)
        for (int i = 0; i < w; ++i)
        {
            const bool corner = (i < 4 || i >= w - 4) && (j < 4 || j >= h - 4) &&
                                ((i < 4 ? 4 - i : i - w + 5) + (j < 4 ? 4 - j : j - h + 5)) > 5;
            if (corner) continue;
            unsigned n = static_cast<unsigned>(i / 5) * 73856093U ^ static_cast<unsigned>(j / 5) * 19349663U ^ static_cast<unsigned>(item) * 83492791U;
            n = (n ^ n >> 13) * 1274126177U;
            const int d = (static_cast<int>(n >> 24) - 128) / (flat ? 14 : 5) - j * 30 / h + 14;
            const auto lit = [d](int v) { v += d * (v + 60) / 255; return static_cast<std::uint8_t>(v < 0 ? 0 : v > 255 ? 255 : v); };
            c.blend(x + i, y + j, {lit(k.r), lit(k.g), lit(k.b)}, 256);
        }
}

int hint(Canvas &c, int x, int y, Glyph b, const char *what) noexcept
{
    c.button(x, y, b);
    return x + 42 + c.text(x + 42, y + 1, Font::Small, what, dim) + 26;
}
void draw_bar(Canvas &c) noexcept
{
    c.rect(0, bar_y, screen_w, screen_h - bar_y, back);
    c.rect(0, bar_y, screen_w, 2, {44, 50, 72});
    c.key(28, bar_y + 14, "L1");
    c.text(152, bar_y + 13, Font::Small, category_names[g->category], accent, Align::Centre);
    c.key(232, bar_y + 14, "R1");
    char text[40];
    std::snprintf(text, sizeof text, "Brush %d", g->radius * 2 + 1);
    c.text(152, bar_y + 60, Font::Medium, text, ink, Align::Centre);
    const int n = items_in(g->category);
    for (int k = 0; k < n; ++k)
    {
        const int x = 306 + k * 146, item = categories[g->category][k];
        const bool on = k == g->item[g->category];
        c.panel(x, bar_y + 12, 138, 96, 12, on ? card_hi : card);
        if (on) c.frame(x, bar_y + 12, 138, 96, 12, 3, accent);
        swatch(c, x + 12, bar_y + 22, 114, 40, item);
        c.text(x + 69, bar_y + 69, Font::Small, item_name(item), on ? ink : dim, Align::Centre);
    }
    // What is selected already shows in the strip, so the right side is for help.
    const int x = 1500;
    c.button(x, bar_y + 18, Glyph::Triangle);
    c.text(x + 42, bar_y + 19, Font::Small, "All elements", dim);
    c.button(x, bar_y + 64, Glyph::Square);
    c.text(x + 42, bar_y + 65, Font::Small, g->paused ? "Continue" : "Pause", g->paused ? accent : dim);
    int k = c.key(x + 194, bar_y + 18, "OPTIONS");
    c.text(x + 202 + k, bar_y + 19, Font::Small, "Menu", dim);
    k = c.key(x + 194, bar_y + 64, "L3");
    c.text(x + 202 + k, bar_y + 65, Font::Small, "Undo", dim);
}

void draw_palette(Canvas &c) noexcept
{
    c.rect(0, 0, screen_w, screen_h, {8, 9, 16}, 226);
    c.text(60, 24, Font::Large, "Elements", ink);
    for (int r = 0; r < category_count; ++r)
    {
        const int y = 116 + r * 132;
        c.text(212, y + 40, Font::Medium, category_names[r], r == g->pal_row ? accent : dim, Align::Right);
        for (int k = 0; k < items_in(r); ++k)
        {
            const int x = 236 + k * 180, item = categories[r][k];
            const bool on = r == g->pal_row && k == g->pal_col;
            c.panel(x, y, 170, 122, 14, on ? card_hi : card);
            if (on) c.frame(x, y, 170, 122, 14, 4, accent);
            swatch(c, x + 14, y + 14, 142, 58, item);
            c.text(x + 85, y + 82, Font::Small, item_name(item), on ? ink : dim, Align::Centre);
        }
    }
    const int item = categories[g->pal_row][g->pal_col];
    c.text(60, 930, Font::Medium, item_name(item), accent);
    c.text(60, 974, Font::Medium, item_about(item), ink);
    const int x = hint(c, 1330, 1014, Glyph::Cross, "Choose");
    (void)hint(c, x, 1014, Glyph::Circle, "Back");
}

void picture(Canvas &c, int x, int y, const store::Thumb &t) noexcept
{
    for (int j = 0; j < store::thumb_h * 3; ++j)
        for (int i = 0; i < store::thumb_w * 3; ++i)
        {
            const std::uint32_t p = t[j / 3 * store::thumb_w + i / 3];
            c.blend(x + i, y + j, {static_cast<std::uint8_t>(p), static_cast<std::uint8_t>(p >> 8), static_cast<std::uint8_t>(p >> 16)}, 256);
        }
}

void draw_slots(Canvas &c) noexcept
{
    const bool saving = g->page == Page::Save;
    c.rect(0, 0, screen_w, screen_h, {8, 9, 16}, 226);
    c.text(60, 24, Font::Large, saving ? "Save" : "Load", ink);
    const int n = saving ? store::slots : store::slots + 1;
    for (int k = 0; k < n; ++k)
    {
        const int x = 150 + k % 3 * 550, y = 110 + k / 3 * 310;
        const bool on = k == g->row;
        c.panel(x, y, 520, 294, 16, on ? card_hi : card);
        if (on) c.frame(x, y, 520, 294, 16, 4, accent);
        if (g->has[k]) picture(c, x + 20, y + 14, g->thumbs[k]);
        else c.panel(x + 20, y + 14, 480, 240, 8, {18, 20, 32});
        char text[48];
        if (k == store::slots) std::snprintf(text, sizeof text, "Automatic save");
        else if (saving && g->confirm == k) std::snprintf(text, sizeof text, "Press again to replace this one");
        else std::snprintf(text, sizeof text, g->has[k] ? "World %d" : "World %d - empty", k + 1);
        c.text(x + 260, y + 258, Font::Small, text, g->confirm == k ? accent : on ? ink : dim, Align::Centre);
    }
    const int x = hint(c, 1330, 1034, Glyph::Cross, saving ? "Save here" : "Load");
    (void)hint(c, x, 1034, Glyph::Circle, "Back");
}

void draw_menu(Canvas &c) noexcept
{
    c.rect(0, 0, screen_w, screen_h, {8, 9, 16}, 130);
    c.panel(120, 90, 700, 900, 24, back, 244);
    c.text(170, 116, Font::Large, "Grainfall", ink);
    for (int k = 0; k < m_count; ++k)
    {
        const int y = 204 + k * 58;
        const bool on = k == g->row;
        if (on) { c.panel(150, y, 640, 54, 12, card_hi); c.panel(150, y + 8, 6, 38, 3, accent); }
        c.text(178, y + 6, Font::Medium, menu_names[k], on ? ink : dim);
        char v[24] = {};
        switch (k)
        {
        case m_speed: std::snprintf(v, sizeof v, "%s", speed_names[g->speed]); break;
        case m_touch: std::snprintf(v, sizeof v, "%s", g->set.touch_draws ? "Draws" : "Moves the cursor"); break;
        case m_volume: if (g->set.volume == 0) std::snprintf(v, sizeof v, "Off"); else std::snprintf(v, sizeof v, "%d", g->set.volume); break;
        case m_rumble: std::snprintf(v, sizeof v, "%s", g->set.rumble ? "On" : "Off"); break;
        case m_fps: std::snprintf(v, sizeof v, "%s", g->set.show_fps ? "On" : "Off"); break;
        case m_fast: std::snprintf(v, sizeof v, "%s", !g->set.fast ? "Off" : g->hz < 100 ? "Screen is at 60" : "On"); break;
        default: break;
        }
        c.text(766, y + 6, Font::Medium, v, on ? accent : dim, Align::Right);
    }
    const int x = hint(c, 170, 924, Glyph::Cross, "Choose");
    (void)hint(c, x, 924, Glyph::Circle, "Back");
}

void draw_maps(Canvas &c) noexcept
{
    c.rect(0, 0, screen_w, screen_h, {12, 13, 22});
    int w = c.text(60, 24, Font::Large, "Maps", ink);
    char text[40];
    std::snprintf(text, sizeof text, "%d to play with", maps::total());
    c.text(84 + w, 48, Font::Small, text, dim);
    for (int k = 0; k < maps::group_count; ++k)
    {
        const int y = map_y + k * group_step_y;
        const bool on = k == g->map_group;
        if (on) c.panel(36, y, 296, 68, 12, g->map_side ? card_hi : card);
        if (on && g->map_side) c.frame(36, y, 296, 68, 12, 4, accent);
        c.text(58, y + 13, Font::Medium, maps::group_names[k], on ? accent : dim);
        std::snprintf(text, sizeof text, "%d", maps::count(k));
        c.text(312, y + 18, Font::Small, text, dim, Align::Right);
    }
    const int n = maps::count(g->map_group);
    for (int k = 0; k < n; ++k)
    {
        const int x = map_x + k % maps_wide * map_step_x, y = map_y + k / maps_wide * map_step_y;
        const bool on = k == g->map_item && !g->map_side;
        c.panel(x, y, 370, 248, 14, on ? card_hi : card);
        if (on) c.frame(x, y, 370, 248, 14, 4, accent);
        if (k < g->shots_done && g->shots_group == g->map_group + 1)
            for (int j = 0; j < shot_h; ++j)
                std::memcpy(c.px + (y + 20 + j) * screen_w + x + 25, g->shots[k] + j * shot_w, shot_w * sizeof(std::uint32_t));
        else c.rect(x + 25, y + 20, shot_w, shot_h, {18, 20, 32});
        c.text(x + 185, y + 194, Font::Medium, maps::info(g->map_group, k).name, on ? ink : dim, Align::Centre);
    }
    if (!g->map_side)
    {
        const maps::Info &m = maps::info(g->map_group, g->map_item);
        c.text(60, 930, Font::Medium, m.name, accent);
        c.text(60, 974, Font::Medium, m.about, ink);
    }
    w = c.key(1130, 1014, "L1");
    w += c.key(1138 + w, 1014, "R1");
    c.text(1150 + w, 1015, Font::Small, "Category", dim);
    const int x = hint(c, 1420, 1014, Glyph::Cross, g->map_side ? "Look inside" : "Play");
    (void)hint(c, x, 1014, Glyph::Circle, "Back");
}

void draw_help(Canvas &c) noexcept
{
    constexpr char keys[14][20] = {"Touchpad", "Left stick", "R2", "Cross", "L2", "Right stick", "D-pad left/right",
                                   "D-pad up/down", "L1 / R1", "Triangle", "Circle", "Square", "L3", "R3"};
    constexpr char does[14][72] = {
        "Draw with one or two fingers (the menu can make it move the cursor)",
        "Move the cursor", "Draw at the cursor; press harder for more", "Draw at the cursor", "Erase",
        "Blow wind at the cursor", "Next element", "Brush size", "Next group of elements", "All elements",
        "Pick what is under the cursor", "Pause; you can keep drawing while paused", "Undo the last stroke, map or load",
        "Lightning at the cursor; one step at a time while paused"};
    c.rect(0, 0, screen_w, screen_h, {8, 9, 16}, 150);
    c.panel(240, 60, 1440, 960, 24, back, 246);
    c.text(300, 84, Font::Large, "Controls", ink);
    for (int k = 0; k < 14; ++k)
    {
        c.text(300, 172 + k * 54, Font::Medium, keys[k], accent);
        c.text(600, 172 + k * 54, Font::Medium, does[k], ink);
    }
    (void)hint(c, 300, 958, Glyph::Circle, "Back");
}

void draw(std::uint32_t *screen) noexcept
{
    if (g->page == Page::Maps) // covers everything, so the world needn't be drawn
    {
        map_pictures();
        const int key = 1 + g->map_group + g->map_item * 16 + (g->map_side ? 256 : 0) + g->shots_done * 512;
        if (key == g->maps_key) return; // still there from the last frame
        Canvas c{screen};
        draw_maps(c);
        g->maps_key = key;
        return;
    }
    g->maps_key = 0;
    if (g->beat || g->drawing || g->stepped) shade(g->view, g->world); // else it is as it was
    int sx = 0, sy = 0;
    if (g->shake > 0.4F && !g->paused)
    {
        const float a = static_cast<float>(g->frames) * 2.4F;
        sx = static_cast<int>(std::sin(a) * g->shake);
        sy = static_cast<int>(std::cos(a * 1.31F) * g->shake);
    }
    enlarge(g->view, screen, sx, sy);
    Canvas c{screen};
    if (g->page == Page::Play && g->idle < 240)
    {
        const float r = (static_cast<float>(g->radius) + 0.5F) * 3.0F + 1.0F;
        const float x = (std::floor(g->cx) + 0.5F) * 3.0F, y = (std::floor(g->cy) + 0.5F) * 3.0F;
        const int a = g->idle < 180 ? 220 : (240 - g->idle) * 220 / 60;
        c.ring(x, y, r + 2.0F, 2.0F, {0, 0, 0}, a / 2);
        c.ring(x, y, r, 2.0F, {255, 255, 255}, a);
    }
    std::uint32_t *bar = screen + bar_y * screen_w;
    if (g->page == Page::Play)
    {
        // Drawn again only when something on it changed.
        const int key = 1 + g->category + g->item[g->category] * 8 + g->radius * 128 + (g->paused ? 16384 : 0);
        if (key != g->bar_key)
        {
            draw_bar(c);
            std::memcpy(g->bar, bar, sizeof g->bar);
            g->bar_key = key;
        }
        else std::memcpy(bar, g->bar, sizeof g->bar);
    }
    else c.rect(0, bar_y, screen_w, screen_h - bar_y, back);
    if (g->paused && g->page == Page::Play)
    {
        c.panel(870, 20, 180, 50, 14, back, 220);
        c.text(960, 25, Font::Medium, "Paused", accent, Align::Centre);
    }
    if (g->page == Page::Play && g->message_frames > 0)
    {
        const int a = g->message_frames > 30 ? 256 : g->message_frames * 256 / 30;
        const int w = text_width(Font::Medium, g->message) + 56;
        c.panel(960 - w / 2, 880, w, 54, 16, back, a * 220 / 256);
        c.text(960, 887, Font::Medium, g->message, ink, Align::Centre, a);
    }
    switch (g->page)
    {
    case Page::Palette: draw_palette(c); break;
    case Page::Menu: draw_menu(c); break;
    case Page::Save: case Page::Load: draw_slots(c); break;
    case Page::Help: draw_help(c); break;
    default: break;
    }
    if (g->set.show_fps)
    {
        char t[64];
        std::snprintf(t, sizeof t, "%d fps   %.1f ms   %d grains", static_cast<int>(g->fps + 0.5F), static_cast<double>(g->work_ms), g->world.grains);
        c.panel(1500, 14, 400, 42, 10, back, 200);
        c.text(1700, 19, Font::Small, t, ink, Align::Centre);
    }
}
} // namespace

unsigned long memory_size() noexcept { return sizeof(Game); }
World &world() noexcept { return g->world; }

void start(void *memory, const char *save_folder) noexcept
{
    g = static_cast<Game *>(memory);
    g->set = store::Settings{};
    g->radius = 5;
    g->speed = 2;
    g->confirm = -1;
    g->cx = W / 2.0F;
    g->cy = H / 3.0F;
    g->fps = 60;
    g->hz = 60;
    g->autosave_in = 90;
    g->world.seed = 0x51F15E5DU;
    jobs::start();
    store::folder(save_folder);
    store::read(g->set);
    sound::volume(static_cast<float>(g->set.volume) / 10.0F);
    if (store::load(store::slots, g->world)) say("Picked up where you left off");
    else
    {
        maps::load(g->world, 0, 0);
        say("Draw on the touchpad");
    }
}

bool wants_120() noexcept { return g->set.fast != 0; }
void screen_rate(int hz) noexcept { g->hz = hz; }
void timing(float work_ms) noexcept { g->work_ms += (work_ms - g->work_ms) * 0.05F; }

void frame(const Pad &pad, double dt, std::uint32_t *screen, Feedback &out) noexcept
{
    if (dt > 0.0001) g->fps += (static_cast<float>(1.0 / dt) - g->fps) * 0.05F;
    if (dt > 0.05) dt = 0.05;
    // As with the world below, a little early still counts.
    g->beat_owed += dt * 60.0;
    g->beat = g->beat_owed > 0.93;
    if (g->beat) { g->beat_owed -= 1.0; ++g->frames; }
    if (g->beat_owed > 0.5) g->beat_owed = 0.5;
    g->drawing = g->stepped = false;
    const bool used = pad.held != 0 || pad.touch[0].down || pad.lx != 0 || pad.ly != 0 || pad.rx != 0 || pad.ry != 0 || pad.r2 > 0.05F || pad.mouse;
    if (used) g->idle = 0; else if (g->beat) ++g->idle;
    // A press that closed a menu must not go on to draw.
    static std::uint32_t swallow = 0;
    Pad p = pad;
    swallow &= pad.held;
    p.held &= ~swallow;
    if ((swallow & b_r2) != 0) p.r2 = 0;
    const Page was = g->page;
    if (g->page == Page::Play) play(p, static_cast<float>(dt));
    else if (g->page == Page::Palette) palette(p);
    else if (g->page == Page::Maps) map_browser(p);
    else menu(p);
    if (was != Page::Play && g->page == Page::Play)
    {
        swallow = pad.held;
        g->palette_touch = pad.touch[0].down ? 1 : 0;
    }
    g->before = p.held | swallow;

    // Lightning strikes from play(), above; a step would clear this.
    if (g->world.events.zaps > 0)
    {
        g->world.events.zaps = 0;
        sound::event(sound::Zap, 0.8F, g->cx / (W / 2.0F) - 1.0F);
        if (g->rumble < 0.5F) g->rumble = 0.5F;
    }
    int powder = 0, liquid = 0, fire = 0;
    if (!g->paused && g->page == Page::Play)
    {
        // The world runs at 60 steps a second on any screen. A frame that comes
        // a little early still counts as a whole one, or the motion would stutter.
        g->owed += dt * speeds[g->speed] * 60.0;
        for (int n = 0; n < 2 && g->owed > 0.93; ++n)
        {
            step(g->world);
            g->stepped = true;
            g->owed -= 1.0;
            const Events &e = g->world.events;
            powder += e.powder;
            liquid += e.liquid;
            fire += e.fire;
            if (e.boom > 0.0F)
            {
                sound::event(sound::Boom, e.boom, e.boom_x);
                const float hit = e.boom * 13.0F;
                if (hit > g->shake) g->shake = hit;
                if (e.boom > 0.25F && e.boom * 1.4F > g->rumble) g->rumble = e.boom * 1.4F;
            }
            if (e.pops > 0) sound::event(sound::Pop, 0.6F, 0.0F);
        }
        if (g->owed > 1.0) g->owed = 1.0; // too slow to keep up: run slower, don't pile up
        if (g->owed < -0.5) g->owed = -0.5;
    }
    const auto level = [](int n, float full) { const float v = std::sqrt(static_cast<float>(n) / full); return v > 1.0F ? 1.0F : v; };
    sound::levels(level(powder, 5000.0F), level(liquid, 9000.0F), level(fire, 5000.0F));
    if (g->beat)
    {
        g->shake *= 0.88F;
        g->rumble *= 0.90F;
        if (g->rumble < 0.05F) g->rumble = 0;
        if (g->message_frames > 0) --g->message_frames;
    }
    g->autosave_in -= static_cast<float>(dt);
    // Not in the middle of a stroke, where the short pause would show.
    if (g->autosave_in < 0 && g->idle > 20) autosave();

    draw(screen);
    const float m = g->set.rumble ? (g->rumble > 1.0F ? 1.0F : g->rumble) : 0.0F;
    const Rgb k = item_colour(current());
    out = {static_cast<std::uint8_t>(m * 255.0F), static_cast<std::uint8_t>(m * 170.0F), k.r, k.g, k.b};
}
} // namespace grain
