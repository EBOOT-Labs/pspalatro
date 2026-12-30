#ifndef PSPINTRMAN_STUB_H
#define PSPINTRMAN_STUB_H
/* Host stub: real decls in the PSPSDK pspintrman.h. Bodies + counters live
 * in test_save_load.c (see there). */
unsigned int sceKernelCpuSuspendIntr(void);
void sceKernelCpuResumeIntr(unsigned int flags);
#endif
