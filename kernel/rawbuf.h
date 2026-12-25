/* The capture buffer's contents: RGB565 pixels, every step-th pixel of
 * every step-th row when the buffer is too small for the whole capture.
 * Kept free of psp2kern so the host tests run it. */
#ifndef VJO_RAWBUF_H
#define VJO_RAWBUF_H

#include <stdint.h>

#define RAW_BPP 2

/* Text in a region reduced further than this is not worth recognizing. */
#define RAW_MAX_OCR_STEP 2

/* Pixels left of `len` at this step. */
static inline uint32_t raw_len(uint32_t len, uint32_t step)
{
    return (len + step - 1) / step;
}

/* The smallest step at which a w x h capture fits in cap bytes; 0 if none. */
uint32_t raw_step(uint32_t w, uint32_t h, uint32_t cap);

/* Every step-th of w A8B8G8R8 pixels -> raw_len(w, step) RGB565 ones. */
void raw_pack_row(uint16_t *dst, const uint32_t *abgr, uint32_t w, uint32_t step);

/* n RGB565 pixels -> opaque A8B8G8R8. */
void raw_unpack_row(uint32_t *abgr, const uint16_t *src, uint32_t n);

#endif
