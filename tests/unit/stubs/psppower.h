#pragma once
/* Host stub for the PSPSDK power API — just enough for hal/hal_power.c to
 * compile in host suites. Implementations live in the suites that link it. */

/* PSPSDK pspsdk/include/psppower.h: PSP_POWER_CB_POWER_SWITCH 0x80000000 */
#define PSP_POWER_CB_POWER_SWITCH 0x80000000

int scePowerLock(int lock_type);
int scePowerUnlock(int lock_type);
int scePowerSetClockFrequency(int cpu_mhz, int bus_mhz, int mem_mhz);
int scePowerGetCpuClockFrequencyInt(void);
int scePowerGetBusClockFrequencyInt(void);
int scePowerRegisterCallback(int power_cb, int cbid);
