// Grainfall - splits a loop over a few threads.
// SPDX-License-Identifier: GPL-3.0-or-later
#include "jobs.hpp"

#include <pthread.h>

namespace grain::jobs
{
namespace
{
pthread_mutex_t lock;
pthread_cond_t wake, done;
int threads = 0, next = parts, left = 0;
Work job = nullptr;
void *data = nullptr;

// Takes parts until none remain. Called and left with the lock held.
void take() noexcept
{
    while (next < parts)
    {
        const int part = next++;
        const Work w = job;
        void *const d = data;
        pthread_mutex_unlock(&lock);
        w(d, part);
        pthread_mutex_lock(&lock);
        if (--left == 0) pthread_cond_broadcast(&done);
    }
}
void *worker(void *) noexcept
{
    pthread_mutex_lock(&lock);
    for (;;)
    {
        take();
        pthread_cond_wait(&wake, &lock);
    }
    return nullptr;
}
} // namespace

void start() noexcept
{
    if (pthread_mutex_init(&lock, nullptr) != 0 || pthread_cond_init(&wake, nullptr) != 0 || pthread_cond_init(&done, nullptr) != 0) return;
    for (int k = 1; k < parts; ++k)
    {
        pthread_t t{};
        if (pthread_create(&t, nullptr, worker, nullptr) == 0) ++threads;
    }
}
void run(Work work, void *context) noexcept
{
    if (threads == 0)
    {
        for (int k = 0; k < parts; ++k) work(context, k);
        return;
    }
    pthread_mutex_lock(&lock);
    job = work;
    data = context;
    next = 0;
    left = parts;
    pthread_cond_broadcast(&wake);
    take();
    while (left > 0) pthread_cond_wait(&done, &lock);
    pthread_mutex_unlock(&lock);
}
} // namespace grain::jobs
