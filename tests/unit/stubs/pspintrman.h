#ifndef PSPINTRMAN_STUB_H
#define PSPINTRMAN_STUB_H
/* Host stub: real decls in the PSPSDK pspintrman.h. Bodies + counters live
 * in the suites that link the TU under test (test_save_load, test_audio). */
unsigned int sceKernelCpuSuspendIntr(void);
void sceKernelCpuResumeIntr(unsigned int flags);
#endif
