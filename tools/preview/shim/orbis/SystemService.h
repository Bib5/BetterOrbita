#pragma once
#include <stdint.h>
#define ORBIS_SYSTEM_SERVICE_PARAM_ID_LANG 1
static int sceSystemServiceParamGetInt(int, int32_t *v) { *v = 1; return 0; }
#define ORBIS_SYSTEM_SERVICE_PARAM_ID_DATE_FORMAT 2
#define ORBIS_SYSTEM_SERVICE_PARAM_ID_TIME_FORMAT 3
struct LncAppParam;
extern "C" int sceLncUtilLaunchApp(const char *, const char **, LncAppParam *);
