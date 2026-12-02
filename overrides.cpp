#include "overrides.h"

#include "imports.h"
#include "x86.h"

#include <string.h>

namespace {

const uint32_t G_ENGINE_A = 0x489618;
const uint32_t G_PY_NONE_REF = 0x4712a8;
const uint32_t G_ENGINE_PTR = 0x489620;
const uint32_t OFF_PLAYING = 0x7190;

void set_playing(uint8_t value) {
    uint32_t engine = rd32(G_ENGINE_PTR);
    if (engine)
        wr8(engine + OFF_PLAYING, value);
}

} // namespace

// Skazki's input object stores the hover point used by the next mouse click.
extern "C" int recomp_pointer_place(int32_t x, int32_t y, int32_t width, int32_t height) {
    (void)width;
    (void)height;
    const uint32_t input = rd32(0x00489600);
    if (!input)
        return 0;
    wr32(input + 0xc0c, (uint32_t)x);
    wr32(input + 0xc10, (uint32_t)y);
    return 1;
}

extern "C" void fn_1001fe50(X86 *c);

// Fast path for the plain same-format SDL blits used by the 2D engine. Alpha,
// colour-key, RLE and format conversion retain the original SDL implementation.
extern "C" void skazki_sdl_lower_blit(X86 *c) {
    const uint32_t src = arg(c, 0), src_rect = arg(c, 1);
    const uint32_t dst = arg(c, 2), dst_rect = arg(c, 3);
    if (gm_valid(src, 52) && gm_valid(dst, 52) && gm_valid(src_rect, 8) &&
        gm_valid(dst_rect, 8)) {
        const uint32_t flags = rd32(src);
        const uint32_t src_format = rd32(src + 4), dst_format = rd32(dst + 4);
        if (!(flags & 0x14000u) && src_format && src_format == dst_format &&
            !rd32(src + 0x18) && !rd32(dst + 0x18)) {
            const bool color_key = (flags & 0x1000u) != 0;
            const uint32_t bits = rd8(src_format + 1);
            if (bits && !(bits & 7)) {
                const int32_t sx = (int16_t)rd16(src_rect), sy = (int16_t)rd16(src_rect + 2);
                const int32_t dx = (int16_t)rd16(dst_rect), dy = (int16_t)rd16(dst_rect + 2);
                const int32_t w = (int16_t)rd16(src_rect + 4), h = (int16_t)rd16(src_rect + 6);
                if (sx >= 0 && sy >= 0 && dx >= 0 && dy >= 0 && w > 0 && h > 0) {
                    const uint32_t bytes = (uint32_t)w * (bits / 8);
                    const uint32_t sp = rd16(src + 0x10), dp = rd16(dst + 0x10);
                    uint32_t sa = rd32(src + 0x14) + (uint32_t)sy * sp + (uint32_t)sx * (bits / 8);
                    uint32_t da = rd32(dst + 0x14) + (uint32_t)dy * dp + (uint32_t)dx * (bits / 8);
                    bool valid = true;
                    for (int32_t row = 0; row < h; ++row)
                        valid &= gm_valid(sa + (uint32_t)row * sp, bytes) &&
                                 gm_valid(da + (uint32_t)row * dp, bytes);
                    if (valid) {
                        if (color_key) {
                            const uint32_t key = rd32(src_format + 0x1c);
                            if (bits != 8 && bits != 16 && bits != 32) {
                                fn_1001fe50(c);
                                return;
                            }
                            for (int32_t row = 0; row < h; ++row) {
                                uint32_t s = sa + (uint32_t)row * sp, d = da + (uint32_t)row * dp;
                                for (int32_t x = 0; x < w; ++x) {
                                    if (bits == 8) {
                                        const uint8_t value = rd8(s);
                                        if (value != key)
                                            wr8(d, value);
                                        ++s, ++d;
                                    } else if (bits == 16) {
                                        const uint16_t value = rd16(s);
                                        if (value != key)
                                            wr16(d, value);
                                        s += 2, d += 2;
                                    } else {
                                        const uint32_t value = rd32(s);
                                        if (value != key)
                                            wr32(d, value);
                                        s += 4, d += 4;
                                    }
                                }
                            }
                            c->r[R_EAX] = 0;
                            return;
                        }
                        if (src == dst && da > sa) {
                            for (int32_t row = h - 1; row >= 0; --row)
                                memmove(g_mem + da + (uint32_t)row * dp,
                                        g_mem + sa + (uint32_t)row * sp, bytes);
                        } else {
                            for (int32_t row = 0; row < h; ++row)
                                memmove(g_mem + da + (uint32_t)row * dp,
                                        g_mem + sa + (uint32_t)row * sp, bytes);
                        }
                        c->r[R_EAX] = 0;
                        return;
                    }
                }
            }
        }
    }
    fn_1001fe50(c);
}

extern "C" void fn_004140b0(X86 *c);

// Keep the reference RLE implementation while the scaled-image path is being
// validated. The cooperative poll preserves the original thread timing.
extern "C" void skazki_rle_blit(X86 *c) {
    recomp_backedge_poll();
    fn_004140b0(c);
}

// Complete StartAvi immediately while preserving the state left by a movie
// that reached its end. Videos are intentionally skipped for this port.
extern "C" void skazki_StartAvi_native(X86 *c) {
    uint32_t engine = rd32(G_ENGINE_A);
    if (engine) {
        wr32(engine + 0x234, rd32(engine + 0x234) + 1);
        wr8(engine + 0x23b, 0);
    }
    set_playing(0);

    uint32_t none = rd32(G_PY_NONE_REF);
    wr32(none, rd32(none) + 1);
    c->r[R_EAX] = none;
}

extern "C" void skazki_movie_pump_native(X86 *c) {
    set_playing(0);
    c->r[R_EAX] = 0;
}
