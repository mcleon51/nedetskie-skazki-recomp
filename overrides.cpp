#include "overrides.h"

#include "imports.h"
#include "x86.h"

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
