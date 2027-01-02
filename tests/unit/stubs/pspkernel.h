#pragma once
/* Host stub for the PSPSDK kernel API — just enough for hal/hal_power.c and
 * hal/hal_kernel.c to compile in host suites. Implementations live in the
 * suites that link them. */

#include <psptypes.h>

typedef int SceUID;
typedef unsigned int SceSize; /* psptypes.h on PSP; callbacks.c's thread entry */
/* The real PSPSDK entry type is int (*)(SceSize, void *); the host stub takes
 * the shape hal_kernel_create_thread casts from, so linking it stays
 * warning-free under the host -Wall -Wextra. */
typedef void (*SceKernelThreadEntry)(void *argp);

SceUID sceKernelCreateCallback(const char *name, int (*func)(int, int, void *), void *arg);
int sceKernelRegisterExitCallback(SceUID cbid);
void sceKernelDcacheWritebackInvalidateAll(void);
void sceKernelDcacheWritebackAll(void);
void sceKernelDcacheWritebackRange(const void *ptr, SceSize size);
int sceKernelExitGame(void);
SceSize sceKernelTotalFreeMemSize(void);
SceSize sceKernelMaxFreeMemSize(void);
int sceKernelDelayThread(SceSize usec);
int sceKernelCreateThread(const char *name, SceKernelThreadEntry entry, int priority, int stack_size, unsigned int attr,
                          void *opt);
int sceKernelStartThread(int thid, SceSize argsize, void *argp);
int sceKernelSleepThreadCB(void);
