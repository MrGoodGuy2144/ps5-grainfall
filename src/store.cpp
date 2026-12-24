// Grainfall - worlds and settings on disk.
// SPDX-License-Identifier: GPL-3.0-or-later
#include "store.hpp"

#include <cstdio>
#include <cstring>
#include <fcntl.h>
#include <unistd.h>

namespace grain::store
{
namespace
{
char base[200] = ".";
struct Header { char magic[4]; std::uint32_t version, w, h, thumb_bytes, cell_bytes; };
constexpr Header expected{{'G', 'R', 'N', 'F'}, 1, W, H, sizeof(Thumb), sizeof(World::cells)};
Cell scratch[cell_total];

bool put(int fd, const void *data, std::size_t size) noexcept
{
    const auto *p = static_cast<const char *>(data);
    while (size > 0)
    {
        const auto n = ::write(fd, p, size > 262144 ? 262144 : size);
        if (n <= 0) return false;
        p += n;
        size -= static_cast<std::size_t>(n);
    }
    return true;
}
bool get(int fd, void *data, std::size_t size) noexcept
{
    auto *p = static_cast<char *>(data);
    while (size > 0)
    {
        const auto n = ::read(fd, p, size);
        if (n <= 0) return false;
        p += n;
        size -= static_cast<std::size_t>(n);
    }
    return true;
}
void name(char (&out)[256], int slot, const char *tail) noexcept
{
    if (slot >= slots) std::snprintf(out, sizeof out, "%s/auto.world%s", base, tail);
    else std::snprintf(out, sizeof out, "%s/slot%d.world%s", base, slot + 1, tail);
}
int open_world(int slot) noexcept
{
    char path[256];
    name(path, slot, "");
    const int fd = ::open(path, O_RDONLY);
    if (fd < 0) return -1;
    Header h{};
    if (!get(fd, &h, sizeof h) || std::memcmp(&h, &expected, sizeof h) != 0)
    {
        ::close(fd);
        return -1;
    }
    return fd;
}
} // namespace

void folder(const char *path) noexcept { std::snprintf(base, sizeof base, "%s", path); }

bool save(int slot, const World &w, const std::uint32_t *image) noexcept
{
    // A new file first, then the swap: a crash or a full disk keeps the old save.
    static Thumb t;
    for (int y = 0; y < thumb_h; ++y)
        for (int x = 0; x < thumb_w; ++x)
        {
            unsigned r = 0, g = 0, b = 0;
            for (int k = 0; k < 16; ++k)
            {
                const std::uint32_t p = image[(y * 4 + k / 4) * W + x * 4 + k % 4];
                r += p & 255U; g += p >> 8 & 255U; b += p >> 16 & 255U;
            }
            t[y * thumb_w + x] = 0xFF000000U | b / 16 << 16 | g / 16 << 8 | r / 16;
        }
    char path[256], part[256];
    name(path, slot, "");
    name(part, slot, ".part");
    const int fd = ::open(part, O_WRONLY | O_CREAT | O_TRUNC, 0600);
    if (fd < 0) return false;
    bool ok = put(fd, &expected, sizeof expected) && put(fd, t, sizeof t) && put(fd, w.cells, sizeof w.cells);
    ok = ::fsync(fd) == 0 && ok;
    ok = ::close(fd) == 0 && ok;
    if (ok && std::rename(part, path) == 0) return true;
    ::unlink(part);
    return false;
}
bool load(int slot, World &w) noexcept
{
    const int fd = open_world(slot);
    if (fd < 0) return false;
    static Thumb skip;
    const bool ok = get(fd, skip, sizeof skip) && get(fd, scratch, sizeof scratch);
    ::close(fd);
    if (!ok) return false;
    clear(w);
    for (int y = 0; y < H; ++y) std::memcpy(&w.cells[at(0, y)], &scratch[at(0, y)], W * sizeof(Cell));
    sanitise(w);
    return true;
}
bool thumb(int slot, Thumb &t) noexcept
{
    const int fd = open_world(slot);
    if (fd < 0) return false;
    const bool ok = get(fd, t, sizeof t);
    ::close(fd);
    return ok;
}
void write(const Settings &s) noexcept
{
    char path[256], text[96];
    std::snprintf(path, sizeof path, "%s/settings.txt", base);
    const int n = std::snprintf(text, sizeof text, "volume=%d\nrumble=%d\ntouch=%d\nfps=%d\nfast=%d\n", s.volume, s.rumble, s.touch_draws, s.show_fps, s.fast);
    const int fd = ::open(path, O_WRONLY | O_CREAT | O_TRUNC, 0600);
    if (fd < 0) return;
    (void)put(fd, text, static_cast<std::size_t>(n));
    ::close(fd);
}
void read(Settings &s) noexcept
{
    char path[256], text[96] = {};
    std::snprintf(path, sizeof path, "%s/settings.txt", base);
    const int fd = ::open(path, O_RDONLY);
    if (fd < 0) return;
    const auto n = ::read(fd, text, sizeof text - 1);
    ::close(fd);
    if (n <= 0) return;
    const auto value = [&](const char *key, int &out, int most) {
        const char *p = std::strstr(text, key);
        if (p == nullptr) return;
        p += std::strlen(key);
        int v = 0, digits = 0;
        while (*p >= '0' && *p <= '9' && digits < 4) { v = v * 10 + *p++ - '0'; ++digits; }
        if (digits > 0 && v <= most) out = v;
    };
    value("volume=", s.volume, 10);
    value("rumble=", s.rumble, 1);
    value("touch=", s.touch_draws, 1);
    value("fps=", s.show_fps, 1);
    value("fast=", s.fast, 1);
}
} // namespace grain::store
