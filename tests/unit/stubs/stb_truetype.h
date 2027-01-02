#pragma once
/* Host stub for stb_truetype — declarations only for the entry points
 * src/graphics.c calls, plus an opaque font struct sized generously (the
 * production code only ever passes its address). As with stb_image.h, the
 * loaders are dropped by --gc-sections in the #92 suite and the stub bodies
 * fail safe if reached. */

typedef struct stbtt_fontinfo {
    char opaque[256];
} stbtt_fontinfo;

int stbtt_GetFontOffsetForIndex(const unsigned char *data, int index);
int stbtt_InitFont(stbtt_fontinfo *font, const unsigned char *data, int offset);
void stbtt_GetFontVMetrics(const stbtt_fontinfo *font, int *ascent, int *descent, int *line_gap);
float stbtt_ScaleForPixelHeight(const stbtt_fontinfo *font, float height);
int stbtt_FindGlyphIndex(const stbtt_fontinfo *font, int codepoint);
void stbtt_GetCodepointHMetrics(const stbtt_fontinfo *font, int codepoint, int *advance_width, int *left_side_bearing);
void stbtt_GetCodepointBitmapBox(const stbtt_fontinfo *font, int codepoint, float scale_x, float scale_y, int *x0,
                                 int *y0, int *x1, int *y1);
void stbtt_MakeCodepointBitmap(const stbtt_fontinfo *font, unsigned char *output, int out_w, int out_h, int out_stride,
                               float scale_x, float scale_y, int codepoint);
