// Grainfall - the synthesiser.
// SPDX-License-Identifier: GPL-3.0-or-later
#include "sound.hpp"

#include <atomic>
#include <cmath>
#include <cstdint>

namespace grain::sound
{
namespace
{
std::atomic<float> want_sand{0.0F}, want_water{0.0F}, want_fire{0.0F}, want_volume{0.7F};

struct Event { int what; float strength, pan; };
constexpr unsigned ring_size = 32;
Event ring[ring_size];
std::atomic<unsigned> written{0}, taken{0};

struct Voice
{
    int what = -1;
    float strength = 0, pan_l = 0, pan_r = 0, age = 0, phase = 0, low = 0, low2 = 0;
};
constexpr int voice_max = 14;
Voice voices[voice_max];

std::uint32_t seed = 12345;
inline float noise() noexcept
{
    seed ^= seed << 13;
    seed ^= seed >> 17;
    seed ^= seed << 5;
    return static_cast<float>(static_cast<std::int32_t>(seed)) * (1.0F / 2147483648.0F);
}
constexpr float rate = 48000.0F, two_pi = 6.2831853F;

void start(const Event &e) noexcept
{
    int slot = 0;
    float oldest = -1.0F;
    for (int k = 0; k < voice_max; ++k)
    {
        if (voices[k].what < 0) { slot = k; break; }
        if (voices[k].age > oldest) { oldest = voices[k].age; slot = k; }
    }
    Voice v{};
    v.what = e.what;
    v.strength = e.strength;
    const float p = e.pan < -1.0F ? -1.0F : e.pan > 1.0F ? 1.0F : e.pan;
    v.pan_l = 1.0F - 0.45F * (p > 0 ? p : 0);
    v.pan_r = 1.0F + 0.45F * (p < 0 ? p : 0);
    voices[slot] = v;
}

float play(Voice &v) noexcept
{
    const float t = v.age;
    v.age += 1.0F / rate;
    switch (v.what)
    {
    case Boom:
    {
        const float len = 0.35F + 1.1F * v.strength;
        if (t > len * 4.0F) { v.what = -1; return 0; }
        const float env = std::exp(-t / len * 2.2F);
        const float cut = 0.012F + 0.30F * std::exp(-t * 13.0F);
        v.low += (noise() - v.low) * cut;
        v.low2 += (v.low - v.low2) * (cut * 1.6F > 1.0F ? 1.0F : cut * 1.6F);
        v.phase += (34.0F + 80.0F * std::exp(-t * 10.0F)) / rate;
        const float attack = t < 0.002F ? t * 500.0F : 1.0F;
        return (v.low2 * 3.4F + std::sin(v.phase * two_pi) * 0.7F) * env * attack * (0.25F + 0.75F * v.strength);
    }
    case Pop:
    {
        if (t > 0.5F) { v.what = -1; return 0; }
        v.low += (noise() - v.low) * (0.10F + 0.5F * std::exp(-t * 30.0F));
        return v.low * std::exp(-t * 14.0F) * 0.7F * v.strength;
    }
    case Zap:
    {
        if (t > 0.9F) { v.what = -1; return 0; }
        v.phase += (90.0F + 50.0F * noise()) / rate;
        const float buzz = v.phase - std::floor(v.phase) < 0.5F ? 0.5F : -0.5F;
        const float crackle = noise() * (noise() > 0.2F ? 1.0F : 0.1F);
        return (crackle * std::exp(-t * 9.0F) + buzz * 0.35F * std::exp(-t * 7.0F)) * 0.6F * v.strength;
    }
    default:
    {
        if (t > 0.05F) { v.what = -1; return 0; }
        v.phase += (v.what == Click ? 1250.0F : 820.0F) / rate;
        return std::sin(v.phase * two_pi) * std::exp(-t * 110.0F) * 0.16F * v.strength;
    }
    }
}
} // namespace

void levels(float sand, float water, float fire) noexcept
{
    want_sand = sand;
    want_water = water;
    want_fire = fire;
}
void volume(float v) noexcept { want_volume = v; }
void event(What what, float strength, float pan) noexcept
{
    const unsigned w = written.load(std::memory_order_relaxed);
    if (w - taken.load(std::memory_order_acquire) >= ring_size) return;
    ring[w % ring_size] = {what, strength, pan};
    written.store(w + 1, std::memory_order_release);
}

void render(short *out, int frames) noexcept
{
    static float sand = 0, water = 0, fire = 0, vol = 0;
    static float s_low = 0, s_low2 = 0, w_low = 0, w_low2 = 0, f_low = 0, f_low2 = 0;
    static float crackle = 0, crackle_low = 0, drop_phase = 0, drop_env = 0, drop_hz = 500, gain = 1;
    for (unsigned r = taken.load(std::memory_order_relaxed); r != written.load(std::memory_order_acquire);)
    {
        start(ring[r % ring_size]);
        taken.store(++r, std::memory_order_release);
    }
    const float ts = want_sand, tw = want_water, tf = want_fire, tv = want_volume;
    for (int i = 0; i < frames; ++i)
    {
        sand += (ts - sand) * 0.0004F;
        water += (tw - water) * 0.0003F;
        fire += (tf - fire) * 0.0003F;
        vol += (tv - vol) * 0.002F;
        const float n = noise();
        // Sand: a soft hiss, the band between two filters.
        s_low += (n - s_low) * 0.55F;
        s_low2 += (s_low - s_low2) * 0.16F;
        float mix = (s_low - s_low2) * sand * 0.15F;
        // Water: a lower wash, with drops.
        const float n2 = noise();
        w_low += (n2 - w_low) * 0.09F;
        w_low2 += (w_low - w_low2) * 0.018F;
        mix += (w_low - w_low2) * water * 0.42F;
        if (noise() > 1.0F - 0.0007F * water) { drop_env = 0.4F + 0.3F * noise(); drop_hz = 600.0F + 400.0F * noise(); }
        drop_env *= 0.9988F;
        drop_hz += 0.012F;
        drop_phase += drop_hz / rate;
        if (drop_phase > 1.0F) drop_phase -= 1.0F;
        mix += std::sin(drop_phase * two_pi) * drop_env * water * 0.07F;
        // Fire: a rumble, with crackles.
        f_low += (n - f_low) * 0.022F;
        f_low2 += (f_low - f_low2) * 0.03F;
        if (noise() > 1.0F - 0.0011F * (fire > 0.02F ? 0.25F + fire : 0.0F)) crackle = 0.5F + 0.5F * noise();
        crackle *= 0.985F;
        crackle_low += (n2 * crackle - crackle_low) * 0.5F;
        mix += f_low2 * fire * 1.5F + crackle_low * (fire > 1.0F ? 1.0F : 0.3F + 0.7F * fire) * 0.35F;
        float l = mix, r = mix;
        for (Voice &v : voices)
        {
            if (v.what < 0) continue;
            const float s = play(v);
            l += s * v.pan_l;
            r += s * v.pan_r;
        }
        // Many booms at once: turn down smoothly instead of clipping.
        const float peak = std::fabs(l) > std::fabs(r) ? std::fabs(l) : std::fabs(r);
        const float fits = peak > 0.8F ? 0.8F / peak : 1.0F;
        gain = fits < gain ? gain + (fits - gain) * 0.2F : gain + (1.0F - gain) * 0.00008F;
        const auto finish = [&](float s) {
            s *= gain * vol;
            s = s / (1.0F + 0.15F * std::fabs(s));
            s = s > 1.0F ? 1.0F : s < -1.0F ? -1.0F : s;
            return static_cast<short>(s * 32000.0F);
        };
        out[2 * i] = finish(l);
        out[2 * i + 1] = finish(r);
    }
}
} // namespace grain::sound
