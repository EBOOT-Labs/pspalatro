#pragma once
/* Host stub for stb_image — declarations only for the entry points
 * src/graphics.c calls. The suite that links graphics.c (#92) never loads an
 * image: every loader is dropped by --gc-sections, and these bodies (in
 * test_graphics_bind_cache.c) fail safe (NULL, no-op free) if one is reached.
 *
 * Deliberately NOT the real header: stb_image.h is a PSP-SDK-bundled header,
 * and pulling the PSP include tree into a host build drags its libc headers
 * in with it. */

unsigned char *stbi_load(const char *filename, int *x, int *y, int *comp, int req_comp);
unsigned char *stbi_load_from_memory(const unsigned char *buffer, int len, int *x, int *y, int *comp, int req_comp);
void stbi_image_free(void *retval);
