/*
 * test_hal_callbacks.c — GH #91
 *
 * Pins the re-entry guard on the two HAL callback registrations
 * (hal_power_register_suspend_callback, hal_kernel_register_exit_callback).
 * Before the guard, a second call overwrote the global function pointer,
 * created a second kernel callback (leaking the first UID, both shims
 * firing), and the exit path registered its callback even when
 * sceKernelCreateCallback failed (no cbid >= 0 check).
 *
 * Links the REAL hal_power.c/hal_kernel.c with counting sce* stubs:
 * registering twice must create/register only one live UID, keep the first
 * user callback, and never register a failed (negative) cbid. The failure
 * cases run first because the guards key on a successfully kept UID — a
 * failed creation leaves the site unregistered and retryable.
 */
#include <stdio.h>

#include "hal/hal_kernel.h"
#include "hal/hal_power.h"
#include <pspkernel.h> /* host shims in tests/unit/stubs (the real HAL files are linked) */
#include <psppower.h>

/* ── counting sce* stubs ─────────────────────────────────────────────────── */

static int g_create_calls = 0;
static int g_create_should_fail = 0;
static int g_next_uid = 100;
static int g_live_uids = 0; /* successful creations = live kernel callbacks */
static SceUID g_last_created_uid = -1;
static int (*g_last_shim)(int, int, void *) = NULL;

SceUID sceKernelCreateCallback(const char *name, int (*func)(int, int, void *), void *arg) {
    (void)name;
    (void)arg;
    g_create_calls++;
    if (g_create_should_fail)
        return -1;
    g_last_created_uid = g_next_uid++;
    g_live_uids++;
    g_last_shim = func;
    return g_last_created_uid;
}

static int g_power_register_calls = 0;
static SceUID g_power_registered_cbid = -1;

int scePowerRegisterCallback(int power_cb, int cbid) {
    (void)power_cb;
    g_power_register_calls++;
    g_power_registered_cbid = cbid;
    return 0;
}

static int g_exit_register_calls = 0;
static SceUID g_exit_registered_cbid = -1;

int sceKernelRegisterExitCallback(SceUID cbid) {
    g_exit_register_calls++;
    g_exit_registered_cbid = cbid;
    return 0;
}

/* Remaining sce* symbols the linked HAL files reference; inert here. */
int scePowerLock(int lock_type) {
    (void)lock_type;
    return 0;
}
int scePowerUnlock(int lock_type) {
    (void)lock_type;
    return 0;
}
int scePowerSetClockFrequency(int cpu_mhz, int bus_mhz, int mem_mhz) {
    (void)cpu_mhz;
    (void)bus_mhz;
    (void)mem_mhz;
    return 0;
}
int scePowerGetCpuClockFrequencyInt(void) {
    return 222;
}
int scePowerGetBusClockFrequencyInt(void) {
    return 111;
}
void sceKernelDcacheWritebackInvalidateAll(void) {
}
void sceKernelDcacheWritebackAll(void) {
}
void sceKernelDcacheWritebackRange(const void *ptr, SceSize size) {
    (void)ptr;
    (void)size;
}
int sceKernelExitGame(void) {
    return 0;
}
SceSize sceKernelTotalFreeMemSize(void) {
    return 0;
}
SceSize sceKernelMaxFreeMemSize(void) {
    return 0;
}
int sceKernelDelayThread(SceSize usec) {
    (void)usec;
    return 0;
}
int sceKernelCreateThread(const char *name, SceKernelThreadEntry entry, int priority, int stack_size, unsigned int attr,
                          void *opt) {
    (void)name;
    (void)entry;
    (void)priority;
    (void)stack_size;
    (void)attr;
    (void)opt;
    return -1;
}
int sceKernelStartThread(int thid, SceSize argsize, void *argp) {
    (void)thid;
    (void)argsize;
    (void)argp;
    return 0;
}
int sceKernelSleepThreadCB(void) {
    return 0;
}

/* hal_kernel.c's exit route flushes the log first; inert on the host. */
void debug_log_shutdown(void) {
}

/* ── user callbacks ──────────────────────────────────────────────────────── */

static int g_power_a_calls = 0;
static int g_power_a_last_arg1 = 0;
static int g_power_a_last_arg2 = 0;
static void power_cb_a(int arg1, int arg2) {
    g_power_a_calls++;
    g_power_a_last_arg1 = arg1;
    g_power_a_last_arg2 = arg2;
}

static int g_power_b_calls = 0;
static void power_cb_b(int arg1, int arg2) {
    (void)arg1;
    (void)arg2;
    g_power_b_calls++;
}

static int g_exit_a_calls = 0;
static void exit_cb_a(void) {
    g_exit_a_calls++;
}

static int g_exit_b_calls = 0;
static void exit_cb_b(void) {
    g_exit_b_calls++;
}

/* ── checks ──────────────────────────────────────────────────────────────── */

static int failures = 0;

static void expect(int cond, const char *what) {
    if (!cond) {
        fprintf(stderr, "FAIL: %s\n", what);
        failures++;
    }
}

int main(void) {
    /* ── Power callback (#855 site, hal_power.c) ─────────────────────────── */

    /* 1. Creation failure registers nothing with the power API. */
    g_create_should_fail = 1;
    hal_power_register_suspend_callback(power_cb_a);
    expect(g_create_calls == 1, "power: failed attempt still tries to create once");
    expect(g_live_uids == 0, "power: failed creation leaves no live UID");
    expect(g_power_register_calls == 0, "power: cbid < 0 is never registered");

    /* 2. A retry after failure registers exactly one live UID. */
    g_create_should_fail = 0;
    hal_power_register_suspend_callback(power_cb_a);
    expect(g_create_calls == 2, "power: retry after failure creates a callback");
    expect(g_live_uids == 1, "power: exactly one live UID after registration");
    expect(g_power_register_calls == 1, "power: registered with the power API once");
    expect(g_power_registered_cbid == g_last_created_uid, "power: the kept UID is the registered one");
    int (*power_shim)(int, int, void *) = g_last_shim;
    expect(power_shim != NULL, "power: shim captured by the stub");

    /* 3. Re-registration is a no-op: no new UID, first callback kept. */
    hal_power_register_suspend_callback(power_cb_b);
    expect(g_create_calls == 2, "power: second registration creates no new callback");
    expect(g_live_uids == 1, "power: still exactly one live UID kept");
    expect(g_power_register_calls == 1, "power: second registration does not re-register");

    power_shim(7, 8, NULL);
    expect(g_power_a_calls == 1, "power: shim fires the first callback");
    expect(g_power_a_last_arg1 == 7 && g_power_a_last_arg2 == 8, "power: shim forwards both args");
    expect(g_power_b_calls == 0, "power: second callback never replaces the first");

    /* ── Exit callback (hal_kernel.c) ────────────────────────────────────── */

    /* 4. Creation failure must NOT be passed to sceKernelRegisterExitCallback. */
    int creates_before = g_create_calls;
    g_create_should_fail = 1;
    hal_kernel_register_exit_callback(exit_cb_a);
    expect(g_create_calls == creates_before + 1, "exit: failed attempt still tries to create once");
    expect(g_exit_register_calls == 0, "exit: cbid < 0 is never registered");

    /* 5. A retry after failure registers exactly one live UID. */
    g_create_should_fail = 0;
    hal_kernel_register_exit_callback(exit_cb_a);
    expect(g_live_uids == 2, "exit: exactly one new live UID after registration");
    expect(g_exit_register_calls == 1, "exit: registered with the kernel once");
    expect(g_exit_registered_cbid == g_last_created_uid, "exit: the kept UID is the registered one");
    int (*exit_shim)(int, int, void *) = g_last_shim;
    expect(exit_shim != NULL, "exit: shim captured by the stub");

    /* 6. Re-registration is a no-op: no new UID, first callback kept. */
    creates_before = g_create_calls;
    hal_kernel_register_exit_callback(exit_cb_b);
    expect(g_create_calls == creates_before, "exit: second registration creates no new callback");
    expect(g_live_uids == 2, "exit: still exactly one live UID kept for this site");
    expect(g_exit_register_calls == 1, "exit: second registration does not re-register");

    exit_shim(0, 0, NULL);
    expect(g_exit_a_calls == 1, "exit: shim fires the first callback");
    expect(g_exit_b_calls == 0, "exit: second callback never replaces the first");

    if (failures) {
        fprintf(stderr, "%d check(s) FAILED\n", failures);
        return 1;
    }
    printf("test_hal_callbacks: all checks passed\n");
    return 0;
}
