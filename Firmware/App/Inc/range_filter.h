#ifndef RANGE_FILTER_H
#define RANGE_FILTER_H

#include "project_types.h"

/* Loc bat doi xung cho mau khoang cach.
 *   - "Gan" (value < near_below_mm): nhan ngay. Bo lo vat can nguy hiem hon
 *     la nhan nham mot mau gan.
 *   - "Thoang" (value >= near_below_mm): can `confirm` mau OK lien tiep moi
 *     duoc coi la thoang. Trong luc cho xac nhan, dau ra giu gia tri gan nhat
 *     (bao thu); khi du, dau ra la gia tri NHO NHAT cua cac mau xac nhan.
 *   - Mau khong OK di thang qua va cat chuoi xac nhan (khong che loi).
 * Module thuan C, khong HAL/RTOS. Moi ngoai le ve tham so la [DO]. */
typedef struct {
    uint32_t near_below_mm;
    uint32_t held_mm;
    uint32_t min_clear_mm;
    uint8_t confirm;
    uint8_t clear_count;
} range_filter_t;

void range_filter_init(range_filter_t *filter, uint32_t near_below_mm, uint8_t confirm);
sample_t range_filter_apply(range_filter_t *filter, const sample_t *in);

#endif
