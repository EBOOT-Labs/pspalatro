#pragma once
/* Host stub for the PSPSDK kernel API — just enough for hal/hal_power.c to
 * compile in host suites. Implementations live in the suites that link it. */

typedef int SceUID;
typedef unsigned int SceSize; /* psptypes.h on PSP; callbacks.c's thread entry */

SceUID sceKernelCreateCallback(const char *name, int (*func)(int, int, void *), void *arg);
