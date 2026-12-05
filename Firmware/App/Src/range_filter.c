#include "range_filter.h"

void range_filter_init(range_filter_t *filter, uint32_t near_below_mm, uint8_t confirm)
{
    if (filter == NULL) { return; }
    filter->near_below_mm = near_below_mm;
    filter->confirm = (confirm == 0U) ? 1U : confirm;
    filter->clear_count = 0U;
    filter->min_clear_mm = UINT32_MAX;
    /* Chua co bang chung "thoang": gia tri giu la mot muc gan, de FSM khong
     * duoc phep chay truoc khi du mau xac nhan dau tien. */
    filter->held_mm = (near_below_mm == 0U) ? 0U : (near_below_mm - 1U);
}

sample_t range_filter_apply(range_filter_t *filter, const sample_t *in)
{
    sample_t out;

    if (in == NULL) { return (sample_t){ .unit = SAMPLE_UNIT_MM, .status = SAMPLE_ERROR }; }
    out = *in;
    if (filter == NULL) { out.status = SAMPLE_ERROR; return out; }

    if (in->status != SAMPLE_OK) {
        /* Khong che loi: mau hong di thang qua, va chuoi xac nhan bi cat. */
        filter->clear_count = 0U;
        filter->min_clear_mm = UINT32_MAX;
        return out;
    }

    if (in->value < filter->near_below_mm) {
        filter->clear_count = 0U;
        filter->min_clear_mm = UINT32_MAX;
        filter->held_mm = in->value;
        return out;
    }

    if (filter->clear_count < UINT8_MAX) { filter->clear_count++; }
    if (in->value < filter->min_clear_mm) { filter->min_clear_mm = in->value; }

    if (filter->clear_count >= filter->confirm) {
        out.value = filter->min_clear_mm;
        /* Da xac nhan: mau thoang ke tiep khong phai xac nhan lai tu dau,
         * nhung min chi tinh trong cua so dang chay. */
        filter->min_clear_mm = UINT32_MAX;
        filter->clear_count = filter->confirm;
        filter->held_mm = out.value;
        return out;
    }
    out.value = filter->held_mm;
    return out;
}
