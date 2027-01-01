#include "cards.h"

extern const bopti_image_t img_ch1_intervals_cheat;
extern const bopti_image_t img_ch1_parent_funcs;
extern const bopti_image_t img_ch1_rules;
extern const bopti_image_t img_ch1_graphs_shapes;
extern const bopti_image_t img_ch1_disc_extremes;
extern const bopti_image_t img_ch2_exp_log;
extern const bopti_image_t img_ch3_identities1;
extern const bopti_image_t img_ch3_identities2;
extern const bopti_image_t img_ch4_parabola;

static const char * const g_ch_titles[MTH_CH_COUNT] = {
    "ف1: تحليل الدوال والفترات",
    "ف2: الأسية واللوغاريتمية",
    "ف3: المتطابقات المثلثية",
    "ف4: القطع المكافئ"
};

static const MathCard g_cards[MTH_CARD_COUNT] = {
    { 1, "CH1 1/5", "ف1: جدول الفترات والمجال الشامل", &img_ch1_intervals_cheat },
    { 1, "CH1 2/5", "الدوال الأم والتحويلات",          &img_ch1_parent_funcs },
    { 1, "CH1 3/5", "المجال والاتصال ومعدل التغير",   &img_ch1_rules },
    { 1, "CH1 4/5", "أشكال الرسوم البيانية",          &img_ch1_graphs_shapes },
    { 1, "CH1 5/5", "عدم الاتصال والقيم القصوى",      &img_ch1_disc_extremes },
    { 2, "CH2 1/1", "الدوال الأسية واللوغاريتمية",    &img_ch2_exp_log },
    { 3, "CH3 1/2", "المتطابقات الأساسية والأرباع",    &img_ch3_identities1 },
    { 3, "CH3 2/2", "المتطابقات وضعف الزاوية",        &img_ch3_identities2 },
    { 4, "CH4 1/1", "القطع المكافئ الرأسي والأفقي",    &img_ch4_parabola }
};

const MathCard *cards_get(int idx)
{
    if (idx < 0 || idx >= MTH_CARD_COUNT) return &g_cards[0];
    return &g_cards[idx];
}

int cards_first_for_chapter(int chapter)
{
    for (int i = 0; i < MTH_CARD_COUNT; i++) {
        if (g_cards[i].chapter == chapter) return i;
    }
    return 0;
}

int cards_count_for_chapter(int chapter)
{
    int c = 0;
    for (int i = 0; i < MTH_CARD_COUNT; i++) {
        if (g_cards[i].chapter == chapter) c++;
    }
    return c;
}

const char *cards_chapter_title(int chapter)
{
    if (chapter < 1 || chapter > MTH_CH_COUNT) return g_ch_titles[0];
    return g_ch_titles[chapter - 1];
}
