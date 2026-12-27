#ifndef MTHSOLV_CONFIG_H
#define MTHSOLV_CONFIG_H

#include <gint/display.h>

/* fx-CG50 native VRAM resolution (matches gint DWIDTH x DHEIGHT) */
#define SCREEN_W        396
#define SCREEN_H        224

/* Shared layout geometry */
#define TOP_BAR_H        21
#define BOT_BAR_H        18
#define MENU_TOP         23
#define MENU_BOTTOM     203
#define MENU_H          (MENU_BOTTOM - MENU_TOP)
#define MENU_ROW_H       18
#define MENU_ROWS_VIS   (MENU_H / MENU_ROW_H) /* 10 rows */

/* Solver screen layout */
#define EQ_TOP           24
#define EQ_BOTTOM        43
#define RES_BOTTOM      201

/* Limits */
#define MAX_VARS          6
#define MAX_INPUT_LEN    18
#define MAX_LINE_GLYPHS 256
#define MAX_RES_LINES     6

/* Dark navy/teal RGB565 palette matching PHYSOLV & CHMSOLV */
#define COL_BG           C_RGB(2, 3, 5)
#define COL_BG_BAR       C_RGB(4, 6, 10)
#define COL_HDR_TEAL     C_RGB(2, 13, 19)
#define COL_HDR_BORDER   C_RGB(6, 22, 27)
#define COL_SEL_GREEN    C_RGB(3, 13, 8)
#define COL_SEL_BORDER   C_RGB(6, 28, 16)
#define COL_EQ_BG        C_RGB(2, 7, 13)
#define COL_EQ_BORDER    C_RGB(6, 22, 28)
#define COL_EQ_TEXT      C_RGB(10, 29, 31)
#define COL_RES_BG       C_RGB(2, 11, 6)
#define COL_RES_BORDER   C_RGB(6, 28, 15)
#define COL_RES_TEXT     C_RGB(14, 31, 22)
#define COL_ERR_BG       C_RGB(12, 3, 3)
#define COL_ERR_BORDER   C_RGB(30, 10, 10)
#define COL_ERR_TEXT     C_RGB(31, 16, 16)
#define COL_INPUT_BG     C_RGB(3, 5, 9)
#define COL_INPUT_ACT    C_RGB(4, 10, 16)
#define COL_INPUT_BORDER C_RGB(9, 13, 19)
#define COL_INPUT_FOCUS  C_RGB(10, 26, 30)
#define COL_BORDER       C_RGB(9, 12, 17)
#define COL_TEXT         C_RGB(30, 30, 31)
#define COL_TEXT_DIM     C_RGB(17, 19, 23)
#define COL_GOLD         C_RGB(31, 25, 8)
#define COL_CYAN         C_RGB(10, 28, 30)
#define COL_CARD_BG      C_RGB(3, 7, 12)
#define COL_CARD_BORDER  C_RGB(7, 16, 23)

#endif /* MTHSOLV_CONFIG_H */
