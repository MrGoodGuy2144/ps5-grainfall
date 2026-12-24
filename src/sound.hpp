// Grainfall - all sound is made here, no recordings.
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

namespace grain::sound
{
enum What : int { Boom, Pop, Zap, Click, Tick };
// From the game thread.
void levels(float sand, float water, float fire) noexcept; // 0..1
void event(What what, float strength, float pan) noexcept;
void volume(float v) noexcept;
// From the audio thread: stereo, 48 kHz, 16 bit.
void render(short *out, int frames) noexcept;
} // namespace grain::sound
