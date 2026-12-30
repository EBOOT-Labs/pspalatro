#include "global.h"
#include "hal_power.h"
#include <psppower.h>
#include <pspkernel.h>
#include <pspintrman.h>

void hal_power_set_clock(int cpu_mhz, int bus_mhz, int mem_mhz) {
    scePowerSetClockFrequency(cpu_mhz, bus_mhz, mem_mhz);
}

hal_power_clock hal_power_get_clock(void) {
    hal_power_clock c;
#ifdef HOST_TEST
    // Host unit-test build has no PSPSDK: return the PSP default baseline
    // (222 MHz CPU / 111 MHz bus / 166 MHz mem) so callers and the init
    // readback stay linked and exercised without real silicon (#1076).
    c.cpu_mhz = 222;
    c.bus_mhz = 111;
    c.mem_mhz = 166;
#else
    c.cpu_mhz = scePowerGetCpuClockFrequencyInt();
    c.bus_mhz = scePowerGetBusClockFrequencyInt();
    // The PSP memory clock is fixed at 166 MHz on every model (only CPU/bus
    // are adjustable on 333-MHz units), and the PSPSDK pinned by this tree
    // has no scePowerGetMemoryClockFrequencyInt getter (added in newer
    // PSPSDK) — the implicit declaration is a hard error under GCC 14's
    // dev build. Report the constant so the bench log keeps the mem field.
    c.mem_mhz = 166;
#endif
    return c;
}

// ─── Suspend guard (#855) ───────────────────────────────────────────────
// scePowerLock/Unlock ref-counts nothing itself, and there are TWO owners:
// the save guard (save.c, main thread) and the suspend callback's drain
// (callbacks.c, callback thread). Counting here — the one place both owners
// funnel through — makes the interleave safe: guard-lock, callback-lock,
// drain-unlock leaves the kernel lock held (ref 1) until the guard ends. A
// spurious unlock at ref 0 is a no-op instead of releasing someone else's
// lock. The counter is a plain int like the existing save.c/callbacks.c
// flags it now joins, but the two owners run on different threads, so
// every RMW below is interrupt-masked (sweep #4): an unmasked increment
// preempted between read and write loses an update and can drop the
// kernel lock while a write is still in flight.
static int g_suspend_lock_ref = 0;

void hal_power_lock_suspend(void) {
    /* Cross-thread RMW (main thread guard vs callback thread): mask
     * interrupts so a preemption between read and write cannot lose an
     * increment and drop the kernel lock mid-write. */
    unsigned int flags = sceKernelCpuSuspendIntr();
    int first = (g_suspend_lock_ref++ == 0);
    sceKernelCpuResumeIntr(flags);
    if (first)
        scePowerLock(0);
}

void hal_power_unlock_suspend(void) {
    unsigned int flags = sceKernelCpuSuspendIntr();
    int last = (g_suspend_lock_ref > 0 && --g_suspend_lock_ref == 0);
    sceKernelCpuResumeIntr(flags);
    if (last)
        scePowerUnlock(0);
}

// ─── Power callback registration (#855) ─────────────────────────────────
// ponytail: static shim converts PSP's (int,int,void*) kernel-callback
// signature to the simpler (int,int) the user callback uses. The global
// g_suspend_cb is set once at startup, same pattern as hal_kernel.c.
static hal_power_callback_fn g_suspend_cb = NULL;

static int power_callback_shim(int arg1, int arg2, void *common) {
    (void)common;
    if (g_suspend_cb)
        g_suspend_cb(arg1, arg2);
    return 0;
}

void hal_power_register_suspend_callback(hal_power_callback_fn fn) {
    g_suspend_cb = fn;
    SceUID cbid = sceKernelCreateCallback("Power Callback", power_callback_shim, NULL);
    if (cbid >= 0)
        scePowerRegisterCallback(-1, cbid);
}
