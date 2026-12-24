// Grainfall on a PC, for trying things out: a DualSense works in full (touchpad too), or
// mouse = draw / right button = erase, wheel = brush, Q/E = group, A/D or arrows = element,
// Tab = elements, Esc = menu, Space = pause, Enter = choose, Z = undo, L = lightning.
#include "../src/game.hpp"
#include "../src/canvas.hpp"
#include "../src/sound.hpp"
#include <SDL2/SDL.h>
#include <cstdlib>
#include <vector>
using namespace grain;
int main(int argc, char **argv)
{
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_GAMECONTROLLER) != 0) { SDL_Log("%s", SDL_GetError()); return 1; }
    SDL_Window *win = SDL_CreateWindow("Grainfall", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 1600, 900, SDL_WINDOW_RESIZABLE);
    SDL_Renderer *ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_PRESENTVSYNC);
    SDL_RenderSetLogicalSize(ren, screen_w, screen_h);
    SDL_Texture *tex = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ABGR8888, SDL_TEXTUREACCESS_STREAMING, screen_w, screen_h);
    SDL_AudioSpec want{};
    want.freq = 48000; want.format = AUDIO_S16SYS; want.channels = 2; want.samples = 512;
    want.callback = [](void *, Uint8 *out, int n) { sound::render(reinterpret_cast<short *>(out), n / 4); };
    std::vector<std::uint32_t> screen(screen_w * screen_rows);
    start(std::calloc(1, memory_size()), argc > 1 ? argv[1] : ".");
    const auto dev = SDL_OpenAudioDevice(nullptr, 0, &want, nullptr, 0);
    SDL_PauseAudioDevice(dev, 0);
    SDL_GameController *pad = nullptr;
    Uint64 last = SDL_GetPerformanceCounter();
    SDL_DisplayMode mode{};
    (void)SDL_GetCurrentDisplayMode(SDL_GetWindowDisplayIndex(win), &mode);
    screen_rate(mode.refresh_rate);
    float mx = 0, my = 0;
    for (;;)
    {
        SDL_Event e;
        bool moved = false;
        std::uint32_t once = 0;
        while (SDL_PollEvent(&e))
        {
            if (e.type == SDL_QUIT) { SDL_Quit(); return 0; }
            if (e.type == SDL_MOUSEMOTION) { mx = e.motion.x; my = e.motion.y; moved = true; }
            if (e.type == SDL_MOUSEWHEEL) once |= e.wheel.y > 0 ? b_up : b_down;
            if (e.type == SDL_CONTROLLERDEVICEADDED && pad == nullptr) pad = SDL_GameControllerOpen(e.cdevice.which);
            if (e.type == SDL_CONTROLLERDEVICEREMOVED) { SDL_GameControllerClose(pad); pad = nullptr; }
        }
        Pad p;
        p.held = once;
        const Uint8 *k = SDL_GetKeyboardState(nullptr);
        constexpr struct { int key; std::uint32_t b; } keys[] = {
            {SDL_SCANCODE_Q, b_l1}, {SDL_SCANCODE_E, b_r1}, {SDL_SCANCODE_A, b_left}, {SDL_SCANCODE_D, b_right},
            {SDL_SCANCODE_LEFT, b_left}, {SDL_SCANCODE_RIGHT, b_right}, {SDL_SCANCODE_UP, b_up}, {SDL_SCANCODE_DOWN, b_down},
            {SDL_SCANCODE_TAB, b_triangle}, {SDL_SCANCODE_ESCAPE, b_options}, {SDL_SCANCODE_SPACE, b_square},
            {SDL_SCANCODE_RETURN, b_cross}, {SDL_SCANCODE_BACKSPACE, b_circle}, {SDL_SCANCODE_Z, b_l3}, {SDL_SCANCODE_L, b_r3}};
        for (const auto &m : keys) if (k[m.key]) p.held |= m.b;
        const Uint32 mouse = SDL_GetMouseState(nullptr, nullptr);
        p.mouse = moved || mouse != 0;
        p.mouse_x = mx; p.mouse_y = my;
        if (mouse & SDL_BUTTON_LMASK) p.held |= b_cross;
        if (mouse & SDL_BUTTON_RMASK) p.held |= b_l2;
        if (pad != nullptr)
        {
            constexpr struct { SDL_GameControllerButton key; std::uint32_t b; } buttons[] = {
                {SDL_CONTROLLER_BUTTON_A, b_cross}, {SDL_CONTROLLER_BUTTON_B, b_circle}, {SDL_CONTROLLER_BUTTON_X, b_square},
                {SDL_CONTROLLER_BUTTON_Y, b_triangle}, {SDL_CONTROLLER_BUTTON_START, b_options}, {SDL_CONTROLLER_BUTTON_LEFTSTICK, b_l3},
                {SDL_CONTROLLER_BUTTON_RIGHTSTICK, b_r3}, {SDL_CONTROLLER_BUTTON_LEFTSHOULDER, b_l1}, {SDL_CONTROLLER_BUTTON_RIGHTSHOULDER, b_r1},
                {SDL_CONTROLLER_BUTTON_DPAD_UP, b_up}, {SDL_CONTROLLER_BUTTON_DPAD_DOWN, b_down}, {SDL_CONTROLLER_BUTTON_DPAD_LEFT, b_left},
                {SDL_CONTROLLER_BUTTON_DPAD_RIGHT, b_right}, {SDL_CONTROLLER_BUTTON_TOUCHPAD, b_touch}};
            for (const auto &m : buttons) if (SDL_GameControllerGetButton(pad, m.key)) p.held |= m.b;
            const auto axis = [&](SDL_GameControllerAxis a) { const float v = SDL_GameControllerGetAxis(pad, a) / 32767.0F; return std::abs(v) < 0.15F ? 0.0F : v; };
            p.lx = axis(SDL_CONTROLLER_AXIS_LEFTX); p.ly = axis(SDL_CONTROLLER_AXIS_LEFTY);
            p.rx = axis(SDL_CONTROLLER_AXIS_RIGHTX); p.ry = axis(SDL_CONTROLLER_AXIS_RIGHTY);
            p.l2 = axis(SDL_CONTROLLER_AXIS_TRIGGERLEFT); p.r2 = axis(SDL_CONTROLLER_AXIS_TRIGGERRIGHT);
            for (int f = 0; f < 2 && SDL_GameControllerGetNumTouchpads(pad) > 0; ++f)
            {
                Uint8 down = 0; float pressure = 0;
                SDL_GameControllerGetTouchpadFinger(pad, 0, f, &down, &p.touch[f].x, &p.touch[f].y, &pressure);
                p.touch[f].down = down != 0;
            }
        }
        const Uint64 now = SDL_GetPerformanceCounter();
        const double dt = static_cast<double>(now - last) / static_cast<double>(SDL_GetPerformanceFrequency());
        last = now;
        Feedback fb;
        frame(p, dt, screen.data(), fb);
        timing(static_cast<float>(SDL_GetPerformanceCounter() - now) * 1000.0F / static_cast<float>(SDL_GetPerformanceFrequency()));
        if (pad != nullptr)
        {
            SDL_GameControllerRumble(pad, static_cast<Uint16>(fb.rumble_low * 257), static_cast<Uint16>(fb.rumble_high * 257), 100);
            SDL_GameControllerSetLED(pad, fb.r, fb.g, fb.b);
        }
        SDL_UpdateTexture(tex, nullptr, screen.data(), screen_w * 4);
        SDL_RenderClear(ren);
        SDL_RenderCopy(ren, tex, nullptr, nullptr);
        SDL_RenderPresent(ren);
        if (mode.refresh_rate > 100 && !wants_120()) { SDL_RenderCopy(ren, tex, nullptr, nullptr); SDL_RenderPresent(ren); }
    }
}
