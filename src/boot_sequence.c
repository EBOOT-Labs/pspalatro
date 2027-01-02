// boot_sequence.c — boot splash: EBOOT Labs pixel boot mark -> typed Jimbo -> game.
//
// The sequence is fully self-contained: the boot mark pixels and the Jimbo
// density-ramp rows are embedded here, so it draws before the archive opens and
// without loading any fonts. It is driven from the normal boot loading path
// (game_draw_loading_text + the SFX preload loop) so the animations play DURING
// the existing load instead of before it. The EBOOT mark plays at its normal
// pace on black, dissolves, and the white-on-black Jimbo ASCII types from top
// to bottom / left to right stretched across the remaining load progress;
// game_boot_finish() fades it out for the game hand-off.
// See docs/design/wireframes/boot-sequence.html for the timing reference.
//
// Included from src/main.c after graphics.c (unity build). The includes below
// make the file self-contained under the per-file dev build (DEV_PERFILE_TU),
// where it compiles as its own translation unit with no predecessors (#87);
// in the unity build they are repeats of headers already included, and every
// one of them is pragma-once / include-guarded. They cover, in order: the
// graphics API, texture registry (externs.h), colours and types (global.h);
// texture_stats_slot_add (texture_stats.h); hal_rtc_get_tick[_resolution]
// (hal/hal_rtc.h); hal_kernel_dcache_writeback_invalidate_all and
// hal_kernel_delay_thread (hal/hal_kernel.h); and calloc/free/memalign and
// memset/strlen/strchr (<stdlib.h> / <string.h>, declared directly rather
// than reached transitively through types.h).
#include "global.h"
#include "texture_stats.h"
#include "hal/hal_rtc.h"
#include "hal/hal_kernel.h"
#include <stdlib.h>
#include <string.h>

// The EBOOT logo keeps its normal wall-clock timing; Jimbo's typewriter draw is
// stretched to fill whatever load time remains (finishing as loading completes,
// with a 2.25 s floor). This keeps the opening brisk and avoids a static hold.
#define BOOT_LOGO_IN_END 0.30f
#define BOOT_LOGO_OUT_START 1.00f
#define BOOT_LOGO_OUT_END 1.42f
#define BOOT_TYPE_START 1.30f
#define BOOT_TYPE_MIN_SECS 2.25f
#define BOOT_FADE_SECS 0.45f

#define BOOT_LOGO_W 48
#define BOOT_LOGO_H 48
#define BOOT_LOGO_TEX_W 64
#define BOOT_LOGO_TEX_H 64
#define BOOT_LOGO_DRAW_SIZE 156.0f

// Jimbo art grid: 44x44 cells of 5x5 px (4x4 glyph, 1 px gutter), 220x220 px,
// centred in the 480x272 stage. Texture is 256x256 for a power-of-two swizzle.
#define BOOT_ART_COLS 44
#define BOOT_ART_ROWS 44
#define BOOT_ART_CELL 5
#define BOOT_ART_W (BOOT_ART_COLS * BOOT_ART_CELL)
#define BOOT_ART_H (BOOT_ART_ROWS * BOOT_ART_CELL)
#define BOOT_ART_TEX 256

static const char *const g_boot_jimbo_rows[BOOT_ART_ROWS] = {
    "                        *****",
    "                      **#####*",
    "                    -*########*-",
    "                   *########****",
    "                  *########*    *",
    "                 -*########*    *",
    "                 *#########**  *",
    "                *###########*--",
    "        ****** *#############* ******",
    "      **%%%%%%**#############**%%%%%%**",
    "     *%%%%%%%%%###############%%%%%%%%%*",
    "    *%%%%%%%%%%###############%%%%%%%%%%*",
    "   -#%%%%#%%%%#################%%%%#%%%%#-",
    "   *%%%** *%%%#################%%%* **%%%*",
    "   *%%%*   *%###################%*   *%%%*",
    "  --=%--   *#####===     ===#####*   --%=--",
    "  *    *   *####             ####*   *    *",
    "  *    *  *####%%%         %%%####*  *    *",
    "   ----   *###%%%==%=   =%==%%%###*   ----",
    "          *##@@% ** %   % ** %  ##*",
    "          -*#@@ ====     ====   #*-",
    "           *@@@     %   %        *",
    "          *@@@#      %%%      #   *",
    "          *@@@####=========####   *",
    "           *@@ ###############   *",
    "            -#@ ###=     =###  --",
    "             *@@ ###########   *",
    "              *@@ #########   *",
    "        ---***%@@+  =====   ++%***#--",
    "      **######%%@@@       @@@%%%%###%**",
    "    **#####%%%%%@%@@@@@@@@@%%%@@%%%###%**",
    "  -*#####%%%%@@@#####%%@@####%%%%@%@%####*-",
    "  *###%%%%%%@%%####%%%%%@%%###%%%%%%@%%%##*",
    "**##*##%%%@@%#####%%####%@%%####%%%%%@#####*",
    "**#*****%%%%%####%********%%%###%%%%%*****%*",
    "**#******@%%####%**********%%####%%%******%*",
    "--*******-#####%************#%#####-******-",
    "**##***   *####******   *****%####*   *****",
    "**###*    *####*****     *****####*    ****",
    "  ***     *####****       ****####*     **",
    "          *###****         ****###*",
    "          -*****-           -***#*-",
    "          *****               *###*",
    "          -***-               -***-",
};

static const uint8_t g_boot_glyphs[10][4] = {
    {0x0, 0x0, 0x0, 0x0}, // " "
    {0x0, 0x0, 0x0, 0x4}, // "."
    {0x0, 0x4, 0x0, 0x4}, // ":"
    {0x0, 0x0, 0xE, 0x0}, // "-"
    {0x0, 0xE, 0x0, 0xE}, // "="
    {0x4, 0xE, 0x4, 0x0}, // "+"
    {0xA, 0x4, 0xA, 0x0}, // "*"
    {0xE, 0xE, 0xF, 0xE}, // "#"
    {0xE, 0xD, 0xB, 0x7}, // "%"
    {0xF, 0xF, 0xF, 0xF}, // "@"
};

static const uint32_t g_boot_logo_palette[17] = {
    RGBA_TO_PSP(0, 0, 0, 0),         // 0
    RGBA_TO_PSP(17, 17, 17, 255),    // 1
    RGBA_TO_PSP(17, 34, 34, 255),    // 2
    RGBA_TO_PSP(17, 51, 34, 255),    // 3
    RGBA_TO_PSP(34, 17, 17, 255),    // 4
    RGBA_TO_PSP(34, 85, 68, 255),    // 5
    RGBA_TO_PSP(51, 34, 17, 255),    // 6
    RGBA_TO_PSP(119, 204, 187, 255), // 7
    RGBA_TO_PSP(136, 34, 34, 255),   // 8
    RGBA_TO_PSP(153, 102, 34, 255),  // 9
    RGBA_TO_PSP(187, 119, 34, 255),  // 10
    RGBA_TO_PSP(221, 85, 68, 255),   // 11
    RGBA_TO_PSP(238, 187, 85, 255),  // 12
    RGBA_TO_PSP(238, 204, 85, 255),  // 13
    RGBA_TO_PSP(255, 136, 102, 255), // 14
    RGBA_TO_PSP(255, 238, 170, 255), // 15
    RGBA_TO_PSP(255, 255, 221, 255), // 16
};

static const uint8_t g_boot_logo_indices[BOOT_LOGO_W * BOOT_LOGO_H] = {
    0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,
    0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,
    0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,
    0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12,
    12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 0,  0,  0,  0,
    0,  12, 0,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,
    2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  0,  12, 0,  0,  0,  0,  12, 2,  2,  2,  2,  2,  2,  2,  2,
    2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,
    2,  2,  2,  2,  2,  12, 0,  0,  0,  0,  12, 2,  2,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,
    3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  2,  2,  12, 0,  0,  0,  0,
    12, 2,  2,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,
    3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  2,  2,  12, 0,  0,  0,  0,  12, 2,  2,  3,  3,  3,  3,  3,  3,  3,
    3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,
    3,  3,  2,  2,  12, 0,  0,  0,  0,  12, 2,  2,  3,  3,  3,  3,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,
    1,  1,  1,  1,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  2,  2,  12, 0,  0,  0,  0,  12,
    2,  2,  3,  3,  3,  3,  3,  11, 11, 11, 11, 11, 11, 11, 11, 11, 11, 11, 11, 11, 11, 11, 3,  3,  3,  3,  3,  3,  3,
    3,  3,  3,  3,  3,  3,  9,  3,  3,  3,  3,  2,  2,  12, 0,  0,  0,  0,  12, 2,  2,  12, 12, 3,  3,  3,  14, 14, 14,
    14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 14, 3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  9,  3,  3,
    3,  2,  2,  12, 0,  0,  0,  0,  12, 2,  2,  3,  12, 3,  3,  3,  11, 8,  8,  8,  8,  8,  8,  8,  11, 11, 11, 11, 11,
    11, 11, 3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  9,  3,  3,  3,  2,  2,  12, 0,  0,  0,  0,  12, 2,
    2,  3,  3,  3,  3,  3,  11, 11, 11, 11, 11, 11, 11, 11, 11, 11, 11, 11, 11, 11, 11, 1,  3,  3,  3,  3,  3,  3,  3,
    3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  2,  2,  12, 0,  0,  0,  0,  12, 2,  2,  3,  3,  3,  3,  3,  10, 10, 10, 10,
    10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 1,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  12, 12, 3,
    2,  2,  12, 0,  0,  0,  0,  12, 2,  2,  3,  3,  3,  3,  3,  1,  13, 15, 15, 15, 15, 13, 13, 13, 13, 13, 13, 13, 13,
    13, 1,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  12, 3,  3,  2,  2,  12, 0,  0,  0,  0,  12, 2,  2,
    3,  3,  3,  3,  3,  1,  13, 15, 15, 15, 15, 13, 13, 13, 13, 13, 13, 1,  13, 13, 1,  3,  3,  3,  3,  3,  3,  3,  3,
    3,  3,  3,  3,  3,  3,  12, 3,  3,  2,  2,  12, 0,  0,  0,  0,  12, 2,  2,  3,  3,  3,  3,  3,  1,  13, 15, 15, 15,
    15, 13, 13, 13, 13, 12, 16, 13, 1,  13, 1,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  2,
    2,  12, 0,  0,  0,  0,  12, 2,  2,  3,  3,  3,  3,  3,  1,  13, 15, 15, 15, 15, 13, 13, 13, 13, 1,  1,  16, 16, 13,
    1,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  2,  2,  12, 0,  0,  0,  0,  12, 2,  2,  3,
    3,  3,  3,  3,  1,  13, 15, 15, 15, 15, 13, 13, 13, 13, 13, 13, 1,  1,  12, 16, 3,  3,  3,  3,  3,  3,  3,  3,  3,
    3,  3,  3,  3,  3,  3,  3,  3,  2,  2,  12, 0,  0,  0,  0,  12, 2,  2,  3,  3,  3,  3,  3,  1,  13, 15, 15, 15, 15,
    13, 13, 13, 13, 13, 13, 1,  13, 1,  1,  1,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  2,  2,
    12, 0,  0,  0,  0,  12, 2,  2,  3,  3,  3,  3,  3,  1,  13, 15, 15, 15, 15, 13, 13, 13, 13, 12, 16, 13, 1,  13, 13,
    1,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  2,  2,  12, 0,  0,  0,  0,  12, 2,  2,  3,  3,
    3,  3,  3,  1,  13, 15, 15, 15, 15, 13, 13, 13, 13, 1,  1,  16, 16, 13, 13, 1,  3,  3,  3,  3,  3,  3,  3,  3,  3,
    3,  3,  3,  3,  3,  3,  3,  2,  2,  12, 0,  0,  0,  0,  12, 2,  2,  3,  3,  3,  3,  3,  1,  13, 15, 15, 15, 15, 13,
    13, 13, 13, 13, 13, 1,  1,  12, 16, 1,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  2,  2,  12,
    0,  0,  0,  0,  12, 2,  2,  3,  3,  3,  3,  3,  1,  13, 15, 15, 15, 15, 13, 13, 13, 13, 13, 13, 1,  13, 1,  1,  1,
    3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  2,  2,  12, 0,  0,  0,  0,  12, 2,  2,  3,  3,  3,
    3,  3,  1,  13, 13, 15, 15, 15, 15, 13, 13, 13, 12, 16, 13, 1,  13, 13, 13, 1,  3,  3,  3,  3,  3,  3,  3,  3,  3,
    3,  3,  3,  3,  3,  3,  2,  2,  12, 0,  0,  0,  0,  12, 2,  2,  3,  3,  3,  3,  3,  1,  13, 13, 15, 15, 15, 15, 13,
    13, 13, 1,  1,  16, 16, 13, 13, 13, 1,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  2,  2,  12, 0,
    0,  0,  0,  12, 2,  2,  3,  3,  3,  3,  3,  1,  13, 13, 15, 15, 15, 15, 13, 13, 13, 13, 13, 1,  1,  12, 16, 13, 13,
    1,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  2,  2,  12, 0,  0,  0,  0,  12, 2,  2,  3,  3,  3,  3,
    3,  1,  13, 13, 15, 15, 15, 15, 13, 13, 13, 13, 13, 1,  13, 1,  1,  13, 13, 13, 1,  3,  3,  3,  3,  3,  3,  3,  3,
    3,  3,  3,  3,  3,  2,  2,  12, 0,  0,  0,  0,  12, 2,  2,  3,  3,  3,  3,  3,  1,  13, 11, 1,  1,  12, 12, 12, 1,
    1,  13, 13, 13, 1,  13, 13, 13, 13, 13, 13, 1,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  2,  2,  12, 0,  0,
    0,  0,  12, 2,  2,  3,  3,  3,  3,  1,  13, 13, 13, 1,  5,  5,  7,  5,  5,  1,  13, 13, 13, 13, 13, 13, 13, 13, 13,
    13, 13, 13, 13, 13, 1,  1,  1,  1,  1,  3,  3,  3,  3,  2,  2,  12, 0,  0,  0,  0,  12, 2,  2,  3,  3,  3,  3,  1,
    13, 13, 13, 12, 5,  5,  7,  5,  7,  12, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 1,
    1,  3,  3,  3,  2,  2,  12, 0,  0,  0,  0,  12, 2,  2,  3,  3,  3,  3,  1,  13, 13, 13, 12, 5,  7,  5,  7,  5,  12,
    13, 13, 1,  13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 15, 15, 15, 15, 15, 1,  1,  3,  2,  2,  12, 0,  0,  0,
    0,  12, 2,  2,  3,  3,  3,  3,  1,  13, 13, 13, 12, 5,  5,  5,  5,  5,  12, 13, 13, 13, 1,  13, 13, 13, 13, 13, 13,
    13, 13, 15, 15, 15, 15, 15, 15, 15, 13, 13, 13, 1,  2,  2,  12, 0,  0,  0,  0,  12, 2,  2,  3,  3,  3,  3,  1,  13,
    13, 13, 1,  5,  5,  7,  5,  5,  1,  13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 15, 15, 15, 15, 15, 15, 15, 13,
    13, 13, 1,  2,  2,  12, 0,  0,  0,  0,  12, 2,  2,  3,  3,  3,  1,  13, 13, 13, 13, 1,  1,  12, 12, 12, 1,  1,  13,
    13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 1,  2,  2,  12, 0,  0,  0,  0,
    12, 2,  2,  3,  3,  3,  1,  10, 10, 10, 10, 10, 10, 10, 11, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10,
    13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 1,  2,  12, 0,  0,  0,  0,  12, 2,  2,  3,  3,  3,  1,  10, 10, 10,
    10, 10, 10, 10, 11, 11, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10,
    10, 13, 1,  2,  12, 0,  0,  0,  0,  12, 2,  2,  3,  3,  1,  10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10,
    10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 13, 1,  2,  12, 0,  0,  0,  0,  12,
    2,  2,  3,  3,  1,  10, 9,  9,  9,  9,  9,  9,  9,  9,  9,  9,  9,  9,  9,  9,  9,  9,  9,  9,  9,  9,  9,  9,  9,
    9,  9,  9,  9,  9,  9,  9,  9,  9,  9,  1,  2,  2,  12, 0,  0,  0,  0,  12, 2,  2,  3,  3,  1,  1,  1,  1,  1,  1,
    1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,
    1,  1,  2,  12, 0,  0,  0,  0,  12, 2,  2,  3,  3,  3,  1,  6,  6,  6,  6,  6,  1,  4,  4,  4,  4,  4,  4,  4,  4,
    4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  2,  2,  12, 0,  0,  0,  0,  12, 2,
    2,  3,  3,  1,  1,  6,  6,  6,  6,  6,  1,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,
    4,  4,  4,  4,  4,  4,  4,  4,  4,  1,  2,  2,  12, 0,  0,  0,  0,  12, 2,  2,  3,  3,  1,  1,  6,  6,  6,  6,  6,
    1,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  1,  4,
    2,  2,  12, 0,  0,  0,  0,  12, 2,  2,  2,  2,  2,  1,  1,  1,  1,  1,  1,  1,  2,  2,  2,  2,  2,  2,  2,  2,  2,
    2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  12, 0,  0,  0,  0,  12, 0,  2,
    2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,
    2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  0,  12, 0,  0,  0,  0,  0,  12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12,
    12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12,
    12, 0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,
    0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,
    0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,
    0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,
};

static float boot_clamp01(float t) {
    if (t < 0.0f)
        return 0.0f;
    if (t > 1.0f)
        return 1.0f;
    return t;
}

static float boot_ease_out_cubic(float t) {
    t = boot_clamp01(t);
    float u = 1.0f - t;
    return 1.0f - u * u * u;
}

static float boot_smoother(float t) {
    t = boot_clamp01(t);
    return t * t * t * (t * (t * 6.0f - 15.0f) + 10.0f);
}

static int boot_make_logo_texture(void) {
    uint32_t *px = (uint32_t *)calloc((size_t)BOOT_LOGO_TEX_W * BOOT_LOGO_TEX_H, sizeof(uint32_t));
    if (!px)
        return -1;
    for (int y = 0; y < BOOT_LOGO_H; y++) {
        for (int x = 0; x < BOOT_LOGO_W; x++) {
            uint8_t idx = g_boot_logo_indices[y * BOOT_LOGO_W + x];
            px[y * BOOT_LOGO_TEX_W + x] = g_boot_logo_palette[idx];
        }
    }
    struct Image img;
    img.data = (uint8_t *)px;
    img.w = BOOT_LOGO_TEX_W;
    img.h = BOOT_LOGO_TEX_H;
    img.channels = 4;
    int tex = graphics_load_texture_from_image_16bit(&img, 0, 0);
    free(px);
    return tex;
}

static int boot_make_jimbo_texture(void) {
    // T8 (1 byte/px) rather than 4444: two palette entries (transparent, white)
    // halve the texture's heap cost while it stays resident through the load.
    int slot = 0;
    while (slot < MAX_TEXTURES && g_textures[slot].in_use)
        slot++;
    if (slot >= MAX_TEXTURES)
        return -1;
    uint32_t *pal = (uint32_t *)memalign(16, 256 * sizeof(uint32_t));
    uint8_t *idx = (uint8_t *)memalign(16, (size_t)BOOT_ART_TEX * BOOT_ART_TEX);
    if (!pal || !idx) {
        free(pal);
        free(idx);
        return -1;
    }
    memset(pal, 0, 256 * sizeof(uint32_t));
    pal[1] = COLOR_WHITE;
    memset(idx, 0, (size_t)BOOT_ART_TEX * BOOT_ART_TEX);

    const char *ramp = " .:-=+*#%@";
    for (int y = 0; y < BOOT_ART_ROWS; y++) {
        const char *line = g_boot_jimbo_rows[y];
        int len = (int)strlen(line);
        if (len > BOOT_ART_COLS)
            len = BOOT_ART_COLS;
        for (int x = 0; x < len; x++) {
            const char *hit = strchr(ramp, line[x]);
            if (!hit)
                continue;
            int gi = (int)(hit - ramp);
            if (gi <= 0)
                continue;
            for (int gy = 0; gy < 4; gy++) {
                uint8_t bits = g_boot_glyphs[gi][gy];
                for (int gx = 0; gx < 4; gx++) {
                    if (bits & (1u << (3 - gx))) {
                        int tx = x * BOOT_ART_CELL + gx;
                        int ty = y * BOOT_ART_CELL + gy;
                        idx[ty * BOOT_ART_TEX + tx] = 1;
                    }
                }
            }
        }
    }

    g_textures[slot].in_use = true;
    g_textures[slot].owns_data = true;
    g_textures[slot].width = BOOT_ART_TEX;
    g_textures[slot].height = BOOT_ART_TEX;
    g_textures[slot].data = idx;
    g_textures[slot].palette = pal;
    g_textures[slot].format = GU_PSM_T8;
    g_textures[slot].corner_r = 0;
    g_textures[slot].slice_px = 0;
    hal_kernel_dcache_writeback_invalidate_all();
    g_texture_count++;
    texture_stats_slot_add(BOOT_ART_TEX, BOOT_ART_TEX, GU_PSM_T8, true);
    return slot;
}

static void boot_draw_logo(int logo_tex, float opacity, float scale) {
    if (logo_tex < 0 || opacity <= 0.001f)
        return;
    float size = BOOT_LOGO_DRAW_SIZE * scale;
    float x = (SCREEN_WIDTH - size) * 0.5f;
    float y = (SCREEN_HEIGHT - size) * 0.5f;
    uint32_t color = graphics_color_with_alpha(COLOR_WHITE, opacity);
    graphics_draw_textured_quad_f(logo_tex, x, y, size, size, 0.0f, 0.0f, (float)BOOT_LOGO_W, (float)BOOT_LOGO_H, color,
                                  GRAPHICS_TEXTURE_FILTER_NEAREST);
}

static void boot_draw_jimbo(int art_tex, int full_rows, int partial_cols, float opacity, bool caret_on, int caret_row,
                            int caret_col) {
    if (art_tex < 0 || opacity <= 0.001f)
        return;
    const float x = (SCREEN_WIDTH - BOOT_ART_W) * 0.5f;
    const float y = (SCREEN_HEIGHT - BOOT_ART_H) * 0.5f;
    const float cw = (float)BOOT_ART_CELL;
    uint32_t color = graphics_color_with_alpha(COLOR_WHITE, opacity);
    if (full_rows > 0) {
        int h = full_rows * BOOT_ART_CELL;
        graphics_draw_textured_quad_f(art_tex, x, y, (float)BOOT_ART_W, (float)h, 0.0f, 0.0f, (float)BOOT_ART_W,
                                      (float)h, color, GRAPHICS_TEXTURE_FILTER_NEAREST);
    }
    if (partial_cols > 0 && full_rows < BOOT_ART_ROWS) {
        int w = partial_cols * BOOT_ART_CELL;
        int v = full_rows * BOOT_ART_CELL;
        graphics_draw_textured_quad_f(art_tex, x, y + (float)v, (float)w, cw, 0.0f, (float)v, (float)w, cw, color,
                                      GRAPHICS_TEXTURE_FILTER_NEAREST);
    }
    if (caret_on) {
        float cx = x + (float)(caret_col * BOOT_ART_CELL);
        float cy = y + (float)(caret_row * BOOT_ART_CELL);
        graphics_draw_solid_quad(cx, cy, 4.0f, 5.0f, COLOR_WHITE);
    }
}

static bool g_boot_active = false;
static int g_boot_logo_tex = -1;
static int g_boot_art_tex = -1;
static uint64_t g_boot_start_tick = 0;
static uint64_t g_boot_last_render_tick = 0;
static uint32_t g_boot_tick_res = 1000000;
static float g_boot_progress = 0.0f;
static float g_boot_audio_base = -1.0f;
static float g_boot_type_base_progress = -1.0f;
static bool g_boot_final_drawn = false;

static float boot_elapsed(uint64_t now_tick) {
    return (float)((double)(now_tick - g_boot_start_tick) / (double)g_boot_tick_res);
}

static uint64_t boot_frame_ticks(void) {
    uint64_t t = (uint64_t)(g_boot_tick_res / 60);
    return t ? t : 1;
}

// Typewriter fill: follows loading progress (so it spans the load), bounded by
// a floor of BOOT_TYPE_MIN_SECS so a fast load still draws Jimbo at normal pace.
static float boot_type_progress(float elapsed) {
    if (elapsed < BOOT_TYPE_START)
        return 0.0f;
    if (g_boot_type_base_progress < 0.0f)
        g_boot_type_base_progress = g_boot_progress;
    float by_load;
    if (g_boot_type_base_progress >= 0.999f) {
        by_load = 1.0f;
    } else {
        by_load = (g_boot_progress - g_boot_type_base_progress) / (1.0f - g_boot_type_base_progress);
        by_load = boot_clamp01(by_load);
    }
    float by_time = boot_clamp01((elapsed - BOOT_TYPE_START) / BOOT_TYPE_MIN_SECS);
    return by_load < by_time ? by_load : by_time;
}

static void boot_render(float elapsed, float type_p) {
    graphics_begin_draw();
    graphics_clear(COLOR_BLACK);

    // Phase 1 — EBOOT Labs boot mark, normal timing: ease in, hold, dissolve out.
    float logo_opacity = 0.0f;
    float logo_scale = 0.90f;
    if (elapsed < BOOT_LOGO_IN_END) {
        float e = boot_ease_out_cubic(elapsed / BOOT_LOGO_IN_END);
        logo_opacity = e;
        logo_scale = 0.90f + 0.10f * e;
    } else if (elapsed < BOOT_LOGO_OUT_START) {
        logo_opacity = 1.0f;
        logo_scale = 1.0f;
    } else if (elapsed < BOOT_LOGO_OUT_END) {
        float e = boot_smoother((elapsed - BOOT_LOGO_OUT_START) / (BOOT_LOGO_OUT_END - BOOT_LOGO_OUT_START));
        logo_opacity = 1.0f - e;
        logo_scale = 1.0f + 0.045f * e;
    }
    boot_draw_logo(g_boot_logo_tex, logo_opacity, logo_scale);

    // Phase 2 — Jimbo only: extended typewriter reveal, top to bottom / left to right.
    if (elapsed >= BOOT_TYPE_START) {
        if (type_p < 1.0f) {
            float typed = type_p * (float)(BOOT_ART_ROWS * BOOT_ART_COLS);
            int full_rows = (int)typed / BOOT_ART_COLS;
            int col = (int)typed % BOOT_ART_COLS;
            if (full_rows >= BOOT_ART_ROWS) {
                full_rows = BOOT_ART_ROWS;
                col = 0;
            }
            float opacity = boot_clamp01(0.25f + type_p * 12.0f);
            int caret_row = full_rows < BOOT_ART_ROWS ? full_rows : BOOT_ART_ROWS - 1;
            boot_draw_jimbo(g_boot_art_tex, full_rows, col, opacity, true, caret_row, col);
        } else {
            boot_draw_jimbo(g_boot_art_tex, BOOT_ART_ROWS, 0, 1.0f, false, 0, 0);
        }
    }

    graphics_end_draw_nowait();
}

bool game_boot_active(void) {
    return g_boot_active;
}

void game_boot_start(void) {
    if (g_boot_active)
        return;
    g_boot_logo_tex = boot_make_logo_texture();
    g_boot_art_tex = boot_make_jimbo_texture();

    uint32_t res = 0;
    hal_rtc_get_tick_resolution(&res);
    g_boot_tick_res = res ? res : 1000000;
    hal_rtc_get_tick(&g_boot_start_tick);
    g_boot_last_render_tick = g_boot_start_tick;
    g_boot_progress = 0.0f;
    g_boot_audio_base = -1.0f;
    g_boot_type_base_progress = -1.0f;
    g_boot_final_drawn = false;
    g_boot_active = true;

    // Clear the display straight away so loading never shows a stale frame.
    boot_render(0.0f, 0.0f);
}

void game_boot_tick(void) {
    if (!g_boot_active)
        return;
    uint64_t now = 0;
    hal_rtc_get_tick(&now);
    if (now - g_boot_last_render_tick < boot_frame_ticks())
        return;
    float elapsed = boot_elapsed(now);
    float type_p = boot_type_progress(elapsed);
    if (elapsed >= BOOT_LOGO_OUT_END && type_p >= 1.0f) {
        if (g_boot_final_drawn)
            return;
        g_boot_final_drawn = true;
    }
    g_boot_last_render_tick = now;
    boot_render(elapsed, type_p);
}

// Called for each routine white loading line. Spreads the pre-audio part of
// the load across progress and advances the animation.
void game_boot_loading_message(void) {
    if (!g_boot_active)
        return;
    if (g_boot_progress < 0.20f) {
        g_boot_progress += 0.006f;
        if (g_boot_progress > 0.20f)
            g_boot_progress = 0.20f;
    }
    game_boot_tick();
}

void game_boot_set_progress(float p) {
    if (!g_boot_active)
        return;
    p = boot_clamp01(p);
    if (p > g_boot_progress)
        g_boot_progress = p;
    game_boot_tick();
}

void game_boot_audio_progress(float frac) {
    if (!g_boot_active)
        return;
    if (g_boot_audio_base < 0.0f)
        g_boot_audio_base = g_boot_progress;
    frac = boot_clamp01(frac);
    float p = g_boot_audio_base + (1.0f - g_boot_audio_base) * frac;
    if (p > g_boot_progress)
        g_boot_progress = p;
    game_boot_tick();
}

void game_boot_finish(void) {
    if (!g_boot_active)
        return;
    g_boot_progress = 1.0f;
    uint64_t frame_ticks = boot_frame_ticks();

    // If loading finished before Jimbo's last row, let the remaining draw play
    // at the BOOT_TYPE_MIN_SECS floor before handing off.
    for (;;) {
        uint64_t now = 0;
        hal_rtc_get_tick(&now);
        float elapsed = boot_elapsed(now);
        float type_p = boot_type_progress(elapsed);
        if (elapsed >= BOOT_LOGO_OUT_END && type_p >= 1.0f)
            break;
        if (now - g_boot_last_render_tick >= frame_ticks) {
            g_boot_last_render_tick = now;
            boot_render(elapsed, type_p);
        }
        hal_kernel_delay_thread(1000);
    }
    if (!g_boot_final_drawn) {
        g_boot_final_drawn = true;
        boot_render(BOOT_LOGO_OUT_END + 0.01f, 1.0f);
    }

    // Fade the completed Jimbo out for the hand-off to the game.
    uint64_t fade_start = 0;
    hal_rtc_get_tick(&fade_start);
    for (;;) {
        uint64_t now = 0;
        hal_rtc_get_tick(&now);
        float e = (float)((double)(now - fade_start) / (double)g_boot_tick_res) / BOOT_FADE_SECS;
        if (e > 1.0f)
            e = 1.0f;
        graphics_begin_draw();
        graphics_clear(COLOR_BLACK);
        boot_draw_jimbo(g_boot_art_tex, BOOT_ART_ROWS, 0, 1.0f - boot_smoother(e), false, 0, 0);
        graphics_end_draw();
        if (e >= 1.0f)
            break;
    }

    if (g_boot_logo_tex >= 0)
        graphics_destroy_texture(g_boot_logo_tex);
    if (g_boot_art_tex >= 0) {
        // palette is a separate 1 KB allocation; release it alongside data.
        if (g_boot_art_tex < MAX_TEXTURES)
            free(g_textures[g_boot_art_tex].palette);
        g_textures[g_boot_art_tex].palette = NULL;
        graphics_destroy_texture(g_boot_art_tex);
    }
    g_boot_logo_tex = -1;
    g_boot_art_tex = -1;
    g_boot_active = false;
}
