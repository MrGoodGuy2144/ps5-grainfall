// Grainfall - the PS5 side: picture, controller, sound.
// Based on ps5-native-app-boilerplate, Copyright (C) 2026 BlackBearReloaded.
// SPDX-License-Identifier: GPL-3.0-or-later
#include "../canvas.hpp"
#include "../game.hpp"
#include "../jobs.hpp"
#include "../sound.hpp"

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <emmintrin.h>
#include <pthread.h>
#include <sys/mman.h>
#include <time.h>

struct VideoBuffer { void *data, *metadata, *reserved0, *reserved1; };
struct VideoAttribute { std::uint8_t reserved[80]; };

extern "C"
{
    std::size_t sceKernelGetDirectMemorySize();
    int sceKernelAllocateDirectMemory(std::int64_t start, std::int64_t end, std::size_t length, std::size_t alignment, int type, std::int64_t *out);
    int sceKernelMapDirectMemory(void **address, std::size_t length, int protection, int flags, std::int64_t physical, std::size_t alignment);
    int sceKernelSendNotificationRequest(std::uint32_t device, void *request, std::size_t size, int blocking);
    int sceKernelUsleep(std::uint32_t microseconds);
    int sceSystemServiceHideSplashScreen();
    int sceVideoOutOpen(std::int32_t user, std::int32_t bus, std::int32_t index, const void *param);
    int sceVideoOutSetFlipRate(std::int32_t handle, std::int32_t rate);
    int sceVideoOutSubmitFlip(std::int32_t handle, std::int32_t buffer, std::uint32_t mode, std::int64_t argument);
    int sceVideoOutIsOutputSupported(std::int32_t handle, std::uint64_t mode, const void *option, void *reserved0, std::uint64_t reserved1);
    int sceVideoOutConfigureOutput(std::int32_t handle, std::uint64_t mode, const void *option, void *reserved0, std::uint64_t reserved1);
    int sceVideoOutWaitVblank(std::int32_t handle);
    void sceVideoOutSetBufferAttribute2(VideoAttribute *attribute, std::uint64_t format, std::uint32_t tiling, std::uint32_t width, std::uint32_t height, std::uint64_t option, std::uint32_t dcc, std::uint64_t dcc_clear);
    int sceVideoOutRegisterBuffers2(std::int32_t handle, std::int32_t set, std::int32_t first, VideoBuffer *buffers, std::int32_t count, VideoAttribute *attribute, std::int32_t category, void *option);
    int sceUserServiceInitialize(void *params);
    int sceUserServiceGetInitialUser(int *user);
    int scePadInit();
    int scePadOpen(int user, int type, int index, void *param);
    int scePadReadState(int handle, void *data);
    int scePadSetVibration(int handle, const void *motors);
    int scePadSetVibrationMode(int handle, int mode);
    int scePadSetLightBar(int handle, const void *colour);
    int sceAudioOutInit();
    int sceAudioOutOpen(int user, int type, int index, unsigned length, unsigned rate, unsigned param);
    int sceAudioOutOutput(int handle, const void *data);
}

namespace
{
constexpr std::size_t picture_bytes = 0x1000000, picture_align = 0x200000;

void notify(const char *text) noexcept
{
    static struct { std::uint8_t reserved[45]; char message[3075]; } request;
    std::snprintf(request.message, sizeof request.message, "%s", text);
    (void)sceKernelSendNotificationRequest(0, &request, sizeof request, 0);
}
// Returning from main crashes this kind of app, so stop here instead.
[[noreturn]] void halt(const char *text) noexcept
{
    notify(text);
    for (;;) (void)sceKernelUsleep(1000000);
}

struct Display { int handle; std::uint8_t *picture[2]; };

Display open_display() noexcept
{
    (void)sceSystemServiceHideSplashScreen();
    const int handle = sceVideoOutOpen(0xFF, 0, 0, nullptr);
    if (handle < 0) halt("Grainfall: could not open the screen");
    std::int64_t physical = 0;
    void *mapped = nullptr;
    if (sceKernelAllocateDirectMemory(0, static_cast<std::int64_t>(sceKernelGetDirectMemorySize()), picture_bytes * 2, picture_align, 3, &physical) < 0 ||
        sceKernelMapDirectMemory(&mapped, picture_bytes * 2, 0x33, 0, physical, picture_align) < 0)
        halt("Grainfall: no memory for the picture");
    Display d{handle, {static_cast<std::uint8_t *>(mapped), static_cast<std::uint8_t *>(mapped) + picture_bytes}};
    VideoBuffer buffers[2] = {{d.picture[0], nullptr, nullptr, nullptr}, {d.picture[1], nullptr, nullptr, nullptr}};
    VideoAttribute attribute{};
    (void)sceVideoOutSetFlipRate(handle, 0);
    sceVideoOutSetBufferAttribute2(&attribute, 0x8000000022000000ULL, 0, grain::screen_w, grain::screen_h, 0, 0, 0);
    if (sceVideoOutRegisterBuffers2(handle, 0, 0, buffers, 2, &attribute, 0, nullptr) < 0)
        halt("Grainfall: could not set up the picture");
    return d;
}

// Asks for 120 Hz. This needs a screen that can do it, the console's own setting for it, and
// attribute3 bit 0x40 in param.json; without the bit the answer is 0x80290016.
bool go_120(int handle) noexcept
{
    constexpr std::uint64_t mode_120 = 15;
    if (sceVideoOutIsOutputSupported(handle, mode_120, nullptr, nullptr, 0) <= 0) return false;
    const int answer = sceVideoOutConfigureOutput(handle, mode_120, nullptr, nullptr, 0);
    if (answer == 0) return true;
    char text[96];
    std::snprintf(text, sizeof text, "Grainfall: the console refused 120 Hz (%08x)", static_cast<unsigned>(answer));
    notify(text);
    return false;
}

// The screen's memory is cut into 128x128 blocks with the pixels inside shuffled. Four pixels
// side by side stay together, so copy in fours, in the order they lie in memory.
constexpr unsigned tiled_offset(unsigned x, unsigned y) noexcept
{
    return ((y << 4) & 0x70U) ^ ((y << 5) & 0xF00U) ^ ((y << 9) & 0x1000U) ^ ((y << 8) & 0x4000U) ^ ((x << 2) & 0xCU) ^
           ((x << 5) & 0x380U) ^ ((x << 4) & 0x400U) ^ ((x << 6) & 0x800U) ^ ((x << 9) & 0xA000U);
}
std::uint16_t tile_x[4096], tile_y[4096];

struct CopyJob { const std::uint32_t *from; std::uint8_t *to; };
void copy_part(void *context, int part) noexcept
{
    const auto &job = *static_cast<CopyJob *>(context);
    constexpr int across = grain::screen_w / 128, blocks = across * (grain::screen_rows / 128);
    for (int b = blocks * part / grain::jobs::parts; b < blocks * (part + 1) / grain::jobs::parts; ++b)
    {
        const std::uint32_t *src = job.from + b / across * 128 * grain::screen_w + b % across * 128;
        auto *dst = reinterpret_cast<__m128i *>(job.to + static_cast<std::size_t>(b) * 65536);
        for (int k = 0; k < 4096; ++k)
            _mm_stream_si128(dst + k, _mm_loadu_si128(reinterpret_cast<const __m128i *>(src + tile_y[k] * grain::screen_w + tile_x[k])));
    }
    _mm_sfence();
}

float stick(std::uint8_t v) noexcept
{
    const float f = (static_cast<float>(v) - 127.5F) / 127.5F, a = f < 0 ? -f : f;
    return a < 0.15F ? 0.0F : (f < 0 ? -1.0F : 1.0F) * (a - 0.15F) / 0.85F;
}

void read_pad(int handle, grain::Pad &out) noexcept
{
    out = grain::Pad{};
    alignas(16) std::uint8_t d[512] = {};
    if (handle < 0 || scePadReadState(handle, d) != 0) return;
    std::uint32_t buttons = 0;
    std::memcpy(&buttons, d, sizeof buttons);
    if ((buttons & 0x80000000U) != 0) return; // the console's own menu has the controller
    out.held = buttons;
    out.lx = stick(d[4]);
    out.ly = stick(d[5]);
    out.rx = stick(d[6]);
    out.ry = stick(d[7]);
    out.l2 = static_cast<float>(d[8]) / 255.0F;
    out.r2 = static_cast<float>(d[9]) / 255.0F;
    // Byte 52: number of fingers; from byte 60, eight bytes each: x, y (16 bit), id.
    const int fingers = d[52] > 2 ? 0 : d[52];
    for (int k = 0; k < fingers; ++k)
    {
        std::uint16_t x = 0, y = 0;
        std::memcpy(&x, d + 60 + k * 8, 2);
        std::memcpy(&y, d + 62 + k * 8, 2);
        out.touch[k] = {true, d[64 + k * 8], static_cast<float>(x) / 1919.0F, static_cast<float>(y) / 1079.0F};
    }
}

int audio_port = -1;
void *audio(void *) noexcept
{
    alignas(64) static short buffer[256 * 2];
    for (;;)
    {
        grain::sound::render(buffer, 256);
        if (sceAudioOutOutput(audio_port, buffer) < 0) (void)sceKernelUsleep(5000);
    }
    return nullptr;
}
void start_audio(int user) noexcept
{
    (void)sceAudioOutInit();
    audio_port = sceAudioOutOpen(user, 0, 0, 256, 48000, 1);
    if (audio_port < 0) audio_port = sceAudioOutOpen(255, 0, 0, 256, 48000, 1); // the system user
    pthread_t thread{};
    if (audio_port < 0 || pthread_create(&thread, nullptr, audio, nullptr) != 0) notify("Grainfall: no sound");
}

double now() noexcept
{
    timespec t{};
    (void)clock_gettime(CLOCK_MONOTONIC, &t);
    return static_cast<double>(t.tv_sec) + static_cast<double>(t.tv_nsec) * 1e-9;
}
void *memory(std::size_t size) noexcept
{
    void *p = mmap(nullptr, (size + 0x3FFF) & ~std::size_t{0x3FFF}, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANON, -1, 0);
    if (p == MAP_FAILED) halt("Grainfall: not enough memory");
    return p;
}
} // namespace

int main()
{
    const Display display = open_display();
    for (unsigned y = 0; y < 128; ++y)
        for (unsigned x = 0; x < 128; x += 4)
        {
            const unsigned k = tiled_offset(x, y) >> 4;
            tile_x[k] = static_cast<std::uint16_t>(x);
            tile_y[k] = static_cast<std::uint16_t>(y);
        }
    auto *screen = static_cast<std::uint32_t *>(memory(std::size_t{grain::screen_w} * grain::screen_rows * 4));
    void *game = memory(grain::memory_size());

    (void)sceUserServiceInitialize(nullptr);
    int user = -1;
    (void)sceUserServiceGetInitialUser(&user);
    int pad = scePadInit() == 0 ? scePadOpen(user, 0, 0, nullptr) : -1;
    if (pad >= 0) (void)scePadSetVibrationMode(pad, 2);
    grain::start(game, "/download0");
    start_audio(user);

    bool asked = false, fast = false; // the screen is asked once, and then stays at 120
    std::uint8_t motors[2] = {}, light[4] = {};
    int back = 0;
    double last = now() - 1.0 / 60.0;
    for (;;)
    {
        if (grain::wants_120() && !asked)
        {
            asked = true;
            fast = go_120(display.handle);
            grain::screen_rate(fast ? 120 : 60);
        }
        const double begin = now();
        grain::Pad input;
        read_pad(pad, input);
        grain::Feedback out;
        grain::frame(input, begin - last, screen, out);
        last = begin;
        CopyJob job{screen, display.picture[back]};
        grain::jobs::run(copy_part, &job);
        if (sceVideoOutSubmitFlip(display.handle, back, 1, 0) >= 0) back ^= 1;
        if (pad >= 0)
        {
            const std::uint8_t m[2] = {out.rumble_low, out.rumble_high}, l[4] = {out.r, out.g, out.b, 0};
            if (std::memcmp(m, motors, 2) != 0) { std::memcpy(motors, m, 2); (void)scePadSetVibration(pad, m); }
            if (std::memcmp(l, light, 4) != 0) { std::memcpy(light, l, 4); (void)scePadSetLightBar(pad, l); }
        }
        grain::timing(static_cast<float>((now() - begin) * 1000.0));
        (void)sceVideoOutWaitVblank(display.handle);
        // 60 frames on a screen at 120: every picture stays for two.
        if (fast && !grain::wants_120()) (void)sceVideoOutWaitVblank(display.handle);
    }
}
