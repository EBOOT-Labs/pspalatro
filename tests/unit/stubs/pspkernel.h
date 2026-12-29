#pragma once
/* Host stub for the PSPSDK kernel API — just enough for hal/hal_power.c to
 * compile in host suites. Implementations live in the suites that link it. */

typedef int SceUID;

int sceKernelCpuSuspendIntr(void);
int sceKernelCpuResumeIntr(int enabled);

SceUID sceKernelCreateCallback(const char *name, int (*func)(int, int, void *), void *arg);
