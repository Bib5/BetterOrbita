#pragma once
#include <stddef.h>
#include <stdint.h>
#include <unistd.h>
struct OrbisNotificationRequest { int targetId; char message[1024]; };
static int sceKernelSendNotificationRequest(int, OrbisNotificationRequest *, size_t, int) { return 0; }
static int sceKernelLoadStartModule(const char *, size_t, const void *, int, void *, void *) { return -1; }
static int sceKernelDlsym(int, const char *, void **) { return -1; }
static int sceKernelUsleep(unsigned) { return 0; }
