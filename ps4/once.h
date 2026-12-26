// Two functions in place of OpenOrbis' own. build-mac.sh refuses a program that still has those. The same as
// ps4/ui/realloc.c and ps4/ui/once.cpp of dcord-ps4.
//
// realloc (linked with --wrap=realloc): theirs makes a block of more than 224 KB smaller with mremap(), which the PS4
// does not have; then it copies the whole old block into the smaller new one and writes over what comes after it.
// Dcord crashed that way as it connected to a big account (26.12.2026).
//
// And what the compiler calls around a static inside a function ("static T x = ..."), instead of OpenOrbis' libc++.
// That one asks for the thread's number with syscall(), which OpenOrbis leaves empty: every thread is -1. When two
// threads met at the same static, it took the second for the first and ended the program ("__cxa_guard_acquire
// detected recursive initialization", signal 6). Here the second one waits, as the language says.
#pragma once
#include <pthread.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifndef __APPLE__
extern "C" size_t malloc_usable_size(void *p);
extern "C" __attribute__((weak)) void *__wrap_realloc(void *p, size_t n) { // weak: with Dcord inside, its own is there too
    if (!p) return malloc(n);
    const size_t room = malloc_usable_size(p);
    if (n <= room && n > room / 2) return p; // it fits, and there is not much to give back
    void *const other = malloc(n);
    if (!other) return n <= room ? p : 0;
    memcpy(other, p, n < room ? n : room);
    free(p);
    return other;
}
#endif

namespace once {
static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t changed = PTHREAD_COND_INITIALIZER;
// The first byte says "ready" and is all the compiler looks at; the second, ours, that a thread is at it.
static void done(uint8_t *guard, uint8_t ready) {
    pthread_mutex_lock(&lock);
    guard[1] = 0;
    __atomic_store_n(guard, ready, __ATOMIC_RELEASE);
    pthread_cond_broadcast(&changed);
    pthread_mutex_unlock(&lock);
}
}
extern "C" int __cxa_guard_acquire(uint8_t *guard) {
    if (__atomic_load_n(guard, __ATOMIC_ACQUIRE)) return 0;
    pthread_mutex_lock(&once::lock);
    while (guard[1]) pthread_cond_wait(&once::changed, &once::lock);
    const int mine = !guard[0];
    if (mine) guard[1] = 1;
    pthread_mutex_unlock(&once::lock);
    return mine;
}
extern "C" void __cxa_guard_release(uint8_t *guard) { once::done(guard, 1); }
extern "C" void __cxa_guard_abort(uint8_t *guard) { once::done(guard, 0); }
