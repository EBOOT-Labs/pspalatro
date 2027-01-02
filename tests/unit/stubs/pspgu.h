#pragma once
/* Host stub for the PSPSDK GU API — just enough for src/graphics.c to compile
 * in a host suite. types.h's HOST_TEST branch deliberately does not pull in
 * <pspgu.h> (it numbers the five formats/filters it defines project-locally),
 * so the one suite that links the real graphics TU force-includes this header
 * (`-include stubs/pspgu.h` on that target only, in tests/unit/Makefile).
 * Implementations live in tests/unit/test_graphics_bind_cache.c, where
 * sceGuTexImage is the bind counter the #92 harness asserts on and every other
 * entry point is a no-op.
 *
 * Constant values are host-local and distinct; only equality between them is
 * ever observed here. The five constants types.h already defines under
 * HOST_TEST (GU_NEAREST, GU_LINEAR, GU_PSM_4444, GU_PSM_8888, GU_TFX_MODULATE)
 * are intentionally not defined again. */

typedef struct ScePspFVector3 {
    float x, y, z;
} ScePspFVector3;

#ifndef GU_PSM_T8
#define GU_PSM_T8 5
#endif
#ifndef GU_DIRECT
#define GU_DIRECT 0
#endif
#ifndef GU_FALSE
#define GU_FALSE 0
#endif
#ifndef GU_TRUE
#define GU_TRUE 1
#endif
#ifndef GU_TEXTURE_2D
#define GU_TEXTURE_2D 9
#endif
#ifndef GU_BLEND
#define GU_BLEND 4
#endif
#ifndef GU_DITHER
#define GU_DITHER 6
#endif
#ifndef GU_SCISSOR_TEST
#define GU_SCISSOR_TEST 2
#endif
#ifndef GU_CULL_FACE
#define GU_CULL_FACE 5
#endif
#ifndef GU_SPRITES
#define GU_SPRITES 6
#endif
#ifndef GU_TRIANGLE_FAN
#define GU_TRIANGLE_FAN 5
#endif
#ifndef GU_TRIANGLE_STRIP
#define GU_TRIANGLE_STRIP 4
#endif
#ifndef GU_COLOR_8888
#define GU_COLOR_8888 0x0700
#endif
#ifndef GU_TEXTURE_32BITF
#define GU_TEXTURE_32BITF 0x0300
#endif
#ifndef GU_VERTEX_32BITF
#define GU_VERTEX_32BITF 0x0003
#endif
#ifndef GU_TRANSFORM_3D
#define GU_TRANSFORM_3D 0
#endif
#ifndef GU_COLOR_BUFFER_BIT
#define GU_COLOR_BUFFER_BIT 1
#endif
#ifndef GU_CW
#define GU_CW 0
#endif
#ifndef GU_SMOOTH
#define GU_SMOOTH 2
#endif
#ifndef GU_ADD
#define GU_ADD 0
#endif
#ifndef GU_SRC_ALPHA
#define GU_SRC_ALPHA 2
#endif
#ifndef GU_ONE_MINUS_SRC_ALPHA
#define GU_ONE_MINUS_SRC_ALPHA 3
#endif
#ifndef GU_MODEL
#define GU_MODEL 2
#endif
#ifndef GU_PROJECTION
#define GU_PROJECTION 0
#endif
#ifndef GU_VIEW
#define GU_VIEW 1
#endif
#ifndef GU_TCC_RGBA
#define GU_TCC_RGBA 1
#endif
#ifndef GU_TCC_RGB
#define GU_TCC_RGB 0
#endif

void sceGuInit(void);
void sceGuStart(int op, void *list);
void sceGuFinish(void);
void sceGuSync(int mode, int func);
void *sceGuGetMemory(unsigned int size);
void sceGuDisplay(int state);
void *sceGuSwapBuffers(void);
void sceGuDrawBuffer(int format, void *buf, int stride);
void sceGuDispBuffer(int w, int h, void *buf, int stride);
void sceGuOffset(int x, int y);
void sceGuViewport(int cx, int cy, int w, int h);
void sceGuScissor(int x, int y, int w, int h);
void sceGuEnable(int state);
void sceGuDisable(int state);
void sceGuFrontFace(int order);
void sceGuShadeModel(int model);
void sceGuBlendFunc(int op, int src, int dst, int a, int b);
void sceGuClearColor(unsigned int color);
void sceGuClear(int mask);
void sceGuTexMode(int format, int swizzle, int mipmap, int autoflip);
void sceGuTexImage(int mipmaps, int w, int h, int stride, const void *data);
void sceGuTexFunc(int effect, int color_src);
void sceGuTexFilter(int min, int mag);
void sceGuTexScale(float u, float v);
void sceGuTexOffset(float u, float v);
void sceGuClutMode(int format, int shift, int mask, int auto_load);
void sceGuClutLoad(int num_blocks, const void *clut);
void sceGumMatrixMode(int mode);
void sceGumLoadIdentity(void);
void sceGumTranslate(const ScePspFVector3 *pos);
void sceGumRotateZ(float angle);
void sceGumOrtho(float left, float right, float bottom, float top, float near, float far);
void sceGumDrawArray(int prim, int flags, int count, const void *indices, const void *verts);
void *sceGeEdramGetAddr(void);
