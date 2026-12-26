// If the program crashes: write down where, then end at once. Without this the console makes a crash report of a
// process that is outside its sandbox and can stay in that for good: it does not close any more, and the
// console has to be restarted (25.12.2026).
#pragma once
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "system.h"
#define CRASH_LOG "/data/orbita-crash.txt"

int main();
#ifdef __APPLE__ // tools/run
#include <signal.h>
static int guard_sigaction(int number, const void *now, void *) {
    struct sigaction a = {};
    a.sa_sigaction = (void (*)(int, siginfo_t *, void *))*(void *const *)now, a.sa_flags = SA_SIGINFO | SA_NODEFER;
    return sigaction(number, &a, 0);
}
#define guard_kill kill
#else
extern "C" {
int guard_sigaction(int number, const void *now, void *before) __asm__("sigaction"); // the console's own, not musl's
int guard_kill(int pid, int number) __asm__("kill");
}
#endif
namespace guard {
struct Action { void (*handler)(int, void *, void *); int flags; uint32_t mask[4]; }; // FreeBSD's layout and numbers
enum { ILL = 4, TRAP = 5, ABRT = 6, FPE = 8, KILL = 9, BUS = 10, SEGV = 11, SYS = 12, WITH_INFO = 0x40 };
static int out = -1;
static void say(const char *format, uint64_t a, uint64_t b = 0) {
    char line[96];
    const int n = snprintf(line, sizeof(line), format, (unsigned long long)a, (unsigned long long)b);
    if (n > 0) (void)!write(out, line, n);
}
static void crashed(int number, void *info, void *context) {
    static volatile int once = 0;
    if (__sync_lock_test_and_set(&once, 1)) { // another thread, or this one while it wrote (the end of the stack)
        usleep(500000), guard_kill(getpid(), KILL);
        for (;;) usleep(1000000);
    }
    out = open(CRASH_LOG, O_WRONLY | O_CREAT | O_TRUNC, 0666);
    if (out >= 0) {
        say("signal %llu, main at %llx\n", number, (uint64_t)&main);
        const uint64_t *i = (const uint64_t *)info, *c = (const uint64_t *)context;
        for (int k = 0; k < 10; k++) say("info %02llx: %016llx\n", k * 8, i[k]);
        for (int k = 0; k < 64; k++) say("context %03llx: %016llx\n", k * 8, c[k]); // rip and rsp are in here
        fsync(out);
        // What looks like an address of this program, from here up the stack: the calls that led here.
        const uint64_t *stack = (const uint64_t *)__builtin_frame_address(0), base = (uint64_t)&main & ~0xffffffull;
        for (int k = 0, found = 0; k < 2048 && found < 60; k++)
            if (stack[k] - (base - 0x1000000) < 0x4000000) say("stack +%05llx: %016llx\n", k * 8, stack[k]), found++;
        fsync(out), close(out);
    }
    rejail();
    guard_kill(getpid(), KILL);
    for (;;) usleep(1000000);
}
static void start() {
    enum { AGAIN = 0x10 }; // SA_NODEFER: a crash while writing has to get here too
    Action a = {crashed, WITH_INFO | AGAIN, {0, 0, 0, 0}};
    for (int s : {ILL, TRAP, ABRT, FPE, BUS, SEGV, SYS})
        if (guard_sigaction(s, &a, 0) != 0 && (out = open("/data/orbita-guard.txt", O_WRONLY | O_CREAT | O_TRUNC, 0666)) >= 0)
            say("signal %llu cannot be caught\n", s), close(out);
}
}
