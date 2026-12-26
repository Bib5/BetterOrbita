#pragma once
struct TimeTable { unsigned short year, month, day, hour, minute, second; unsigned microsecond; };
static int sceRtcGetCurrentClockLocalTime(TimeTable *t) { *t = {2026, 12, 25, 21, 47, 0, 0}; return 0; }
