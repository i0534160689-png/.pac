/* FM allowlist policy for UNIWA V2000 research.
 * Frequency units: 0.1 MHz. Portable C; no hardware calls here.
 * This is a reference module, not an integrated PAC patch.
 */
#include <stdint.h>
#include <stddef.h>

static const uint16_t approved[] = {921, 928, 930, 1025, 1076};
#define COUNT (sizeof approved / sizeof approved[0])
#define DEFAULT_FREQ 928u

int fm_allowed(uint32_t freq) {
    for (size_t i = 0; i < COUNT; ++i)
        if (freq == approved[i]) return 1;
    return 0;
}

/* Reject manual entry, presets or timer requests outside the allowlist. */
int fm_request(uint32_t requested, uint16_t *output) {
    if (!output || !fm_allowed(requested)) return 0;
    *output = (uint16_t)requested;
    return 1;
}

/* Never restore an old disallowed station on radio start. */
uint16_t fm_restore(uint32_t previous) {
    return fm_allowed(previous) ? (uint16_t)previous : DEFAULT_FREQ;
}

/* Replace RF auto-seek with deterministic traversal of approved channels. */
uint16_t fm_next(uint32_t current, int forward) {
    if (forward) {
        for (size_t i = 0; i < COUNT; ++i)
            if (approved[i] > current) return approved[i];
        return approved[0];
    }
    for (size_t i = COUNT; i > 0; --i)
        if (approved[i-1] < current) return approved[i-1];
    return approved[COUNT-1];
}

size_t fm_presets(uint16_t *output, size_t capacity) {
    size_t n = capacity < COUNT ? capacity : COUNT;
    if (!output) return 0;
    for (size_t i = 0; i < n; ++i) output[i] = approved[i];
    return n;
}
