#ifndef MTHSOLV_DEFS_H
#define MTHSOLV_DEFS_H

#define MTH_DEFS_CH_COUNT 4

typedef struct {
    const char *tag;
    const char *title_ar;
    const char * const *lines;
    int line_count;
} DefsChapter;

const DefsChapter *defs_get_chapter(int idx);

#endif /* MTHSOLV_DEFS_H */
