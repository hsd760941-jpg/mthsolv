#ifndef MTHSOLV_CARDS_H
#define MTHSOLV_CARDS_H

#include <gint/display.h>

#define MTH_CARD_COUNT 9
#define MTH_CH_COUNT   4

typedef struct {
    int chapter;            /* 1..4 */
    const char *tag;        /* e.g. "CH1 1/2" */
    const char *title_ar;
    const bopti_image_t *img;
} MathCard;

const MathCard *cards_get(int idx);
int cards_first_for_chapter(int chapter);
int cards_count_for_chapter(int chapter);
const char *cards_chapter_title(int chapter);

#endif /* MTHSOLV_CARDS_H */
