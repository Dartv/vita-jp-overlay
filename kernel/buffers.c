/* Per-game capture buffer. Allocated when a game starts and freed when it
 * exits, never at boot, so nothing is held while no game runs. */
#include <psp2kern/kernel/sysclib.h>
#include <psp2kern/kernel/sysmem.h>

#include "vjo_kernel.h"

/* Plain kernel main memory: only the CPU touches it (the display hook writes
 * it, vjoReadRaw copies it out), so it needs neither physical contiguity nor
 * cache maintenance. Some games leave less than a full screen's worth free:
 * then a smaller one, and capture_copy() reduces what does not fit. */
static const uint32_t raw_sizes[] = {RAW_SIZE_FULL, 512 * 1024, 256 * 1024, 128 * 1024};

static int fail_logged; /* once per game: every capture tries again */

/* Makes the buffer hold `need` bytes, or as many as there is memory for: the
 * game may have freed some since the last try. Keeps the old buffer if no
 * larger one is available. Called with the lock held and no capture in
 * progress; the last capture's rows are lost if the buffer is replaced. */
void buffers_reserve(uint32_t need)
{
    int err = 0;
    if (g.raw_cap >= need)
        return;
    for (unsigned i = 0; i < sizeof(raw_sizes) / sizeof(raw_sizes[0]) && raw_sizes[i] > g.raw_cap; i++) {
        void *base = NULL;
        SceUID uid = ksceKernelAllocMemBlock("VjoCapture", SCE_KERNEL_MEMBLOCK_TYPE_KERNEL_RW, raw_sizes[i], NULL);
        if (uid < 0) {
            err = uid;
            continue;
        }
        err = ksceKernelGetMemBlockBase(uid, &base);
        if (err < 0 || !base) {
            ksceKernelFreeMemBlock(uid);
            continue;
        }
        buffers_free();
        g.mem_uid = uid;
        g.raw = (uint8_t *)base;
        g.raw_cap = raw_sizes[i];
        klog("capture buffer: %u KiB at %p", g.raw_cap >> 10, base);
        return;
    }
    if (!g.raw && !fail_logged) {
        fail_logged = 1;
        klog("no memory for a capture buffer: 0x%08X", err);
    }
}

void buffers_free(void)
{
    if (g.mem_uid > 0) {
        ksceKernelFreeMemBlock(g.mem_uid);
        klog("capture buffer freed");
    }
    g.mem_uid = 0;
    g.raw = NULL;
    g.raw_cap = 0;
    g.raw_valid = 0;
    fail_logged = 0;
}
