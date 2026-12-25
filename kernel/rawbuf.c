/* Capture buffer pixels (rawbuf.h). */
#include "rawbuf.h"

uint32_t raw_step(uint32_t w, uint32_t h, uint32_t cap)
{
    uint32_t step = 1;
    if (cap < RAW_BPP)
        return 0;
    while (raw_len(w, step) * raw_len(h, step) * RAW_BPP > cap)
        step++;
    return step;
}

static inline uint16_t rgb565(uint32_t p)
{
    return (uint16_t)((p & 0xF8u) << 8 | (p >> 5 & 0x7E0u) | (p >> 19 & 0x1Fu));
}

void raw_pack_row(uint16_t *dst, const uint32_t *abgr, uint32_t w, uint32_t step)
{
    if (step == 1) { /* nearly always; the compiler vectorizes this loop only */
        for (uint32_t x = 0; x < w; x++)
            dst[x] = rgb565(abgr[x]);
        return;
    }
    for (uint32_t x = 0; x < w; x += step)
        *dst++ = rgb565(abgr[x]);
}

void raw_unpack_row(uint32_t *abgr, const uint16_t *src, uint32_t n)
{
    for (uint32_t i = 0; i < n; i++) {
        uint32_t p = src[i];
        uint32_t r = p >> 11, gg = p >> 5 & 0x3Fu, b = p & 0x1Fu;
        /* The high bits repeated in the low ones: white stays 255. */
        r = r << 3 | r >> 2;
        gg = gg << 2 | gg >> 4;
        b = b << 3 | b >> 2;
        abgr[i] = 0xFF000000u | b << 16 | gg << 8 | r;
    }
}
