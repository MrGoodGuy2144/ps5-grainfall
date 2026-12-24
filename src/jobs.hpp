// Grainfall - splits a loop over a few threads.
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace grain::jobs
{
constexpr int parts = 4;
using Work = void (*)(void *context, int part) noexcept;
void start() noexcept; // without it (or if threads can't be made) everything still runs, on one
void run(Work work, void *context) noexcept; // calls work for part 0..parts-1, returns when all are done
} // namespace grain::jobs
