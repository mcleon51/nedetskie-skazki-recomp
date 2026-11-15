#include "overrides.h"

#include "imports.h"
#include "platform/os.h"
#include "x86.h"

#include <math.h>
#include <string.h>
#include <string>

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

std::string cfunc_name(uint32_t func) {
    if (!func)
        return "?";
    uint32_t ml = rd32(func + 8);
    if (!ml)
        return "?";
    uint32_t name = rd32(ml);
    if (!name || name > 0x20000000u)
        return "?";
    std::string out;
    for (int i = 0; i < 64; ++i) {
        char ch = (char)rd8(name + i);
        if (!ch)
            break;
        out.push_back(ch);
    }
    return out;
}

std::string py_arg_string(X86 *c, int index) {
    uint32_t tuple = arg(c, 1);
    if (!tuple)
        return "";
    uint32_t str = rd32(tuple + 12 + 4 * index);
    if (!str)
        return "";
    uint32_t len = rd32(str + 8);
    if (len > 256)
        len = 256;
    std::string out;
    out.reserve(len);
    for (uint32_t i = 0; i < len; ++i)
        out.push_back((char)rd8(str + 20 + i));
    return out;
}

void dump_menu_background() {
    uint32_t engine = rd32(G_ENGINE_PTR);
    uint32_t owner = engine ? rd32(engine + 0x7d4) : 0;
    uint32_t background = rd32(0x489600);
    uint32_t surface = background ? rd32(background) : 0;
    uint32_t resource = background ? rd32(background + 8) : 0;
    LOGW("skazki background: owner=%08x record=%08x surface=%08x", owner, resource, surface);
    if (!surface)
        return;
    uint32_t flags = rd32(surface);
    uint32_t w = rd32(surface + 8), h = rd32(surface + 12);
    uint32_t pitch = rd16(surface + 16), pixels = rd32(surface + 20);
    LOGW("skazki background: flags=%08x %ux%u pitch=%u pixels=%08x", flags, w, h, pitch, pixels);
    if (!pixels || !w || !h)
        return;
    uint32_t bytes = pitch * h;
    if (bytes > 0x400000)
        bytes = 0x400000;
    uint32_t nonzero = 0;
    for (uint32_t i = 0; i < bytes; ++i)
        nonzero += rd8(pixels + i) != 0;
    LOGW("skazki background: nonzero=%u/%u first=%08x %08x", nonzero, bytes, rd32(pixels),
         rd32(pixels + 4));
}

void dump_resource_index(const std::string &target) {
    uint32_t manager = rd32(0x489610);
    uint32_t count = manager ? rd32(manager + 0x54) : 0;
    uint32_t table = manager ? rd32(manager + 0x58) : 0;
    LOGW("skazki resources: manager=%08x count=%u table=%08x", manager, count, table);
    auto lower = [](char ch) { return (char)(ch >= 'A' && ch <= 'Z' ? ch + 32 : ch); };
    int found = -1;
    if (table && count < 1000000) {
        for (uint32_t i = 0; i < count; ++i) {
            uint32_t entry = table + i * 100;
            uint32_t j = 0;
            for (; j < 99; ++j) {
                char a = (char)rd8(entry + j);
                char b = j < target.size() ? target[j] : 0;
                if (lower(a) != lower(b))
                    break;
                if (!a) {
                    found = (int)i;
                    break;
                }
            }
            if (found >= 0) {
                LOGW("skazki resources: %s index=%d entry=%08x offset=%u size=%u data=%08x",
                     target.c_str(), found, entry, rd32(entry + 0x50), rd32(entry + 0x54),
                     rd32(entry + 0x5c));
                break;
            }
        }
    }
    if (found < 0)
        LOGW("skazki resources: %s not found", target.c_str());
}

bool menu_trace_name(const std::string &name) {
    return name == "LoadLevel" || name == "AddAnim" || name == "AddVisible" ||
           name == "StartMusic" || name == "LoadBack" || name == "PlaySound" ||
           name == "NewGame" || name == "AStart" || name == "AStartW" || name == "Goto1" ||
           name == "SetStable" || name == "Show" || name == "Hide" || name == "Clear" ||
           name == "CallMenu" || name == "StopHero" || name == "HideToolbar" ||
           name == "DoScreenshot";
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

// Native equivalent of the engine's case-sensitive name table walk. Compare a
// byte at a time like the original; libc strcmp may read past the terminator.
extern "C" void skazki_lookup_named_native(X86 *c) {
    const uint32_t name = arg(c, 0);
    const uint32_t self = c->r[R_ECX];
    c->r[R_EAX] = 0;
    if (!name)
        return;
    const int32_t count = (int32_t)rd32(self + 0x4b4);
    for (int32_t i = 0; i < count; ++i) {
        const uint32_t object = rd32(self + 0x4b8 + (uint32_t)i * 4);
        const uint32_t candidate = object + 0x48c;
        for (uint32_t offset = 0;; ++offset) {
            const uint8_t a = rd8(name + offset), b = rd8(candidate + offset);
            if (a != b)
                break;
            if (!a) {
                c->r[R_EAX] = object;
                return;
            }
        }
    }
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

// Keep FMOD's original x87 mixer state and callbacks: the position walk is
// observable by the audio code, so it stays in the translated implementation.
extern "C" void skazki_fmod_mix_walk_native(X86 *c) {
    (void)c;
}

extern "C" void fn_1010f790(X86 *c);

// Optional low-volume stage trace, enabled with RECOMP_SKAZKI_TRACE=1.
extern "C" void skazki_probe_callobject(X86 *c) {
    static const bool trace = recomp_env("SKAZKI_TRACE") != nullptr;
    if (!trace) {
        fn_1010f790(c);
        return;
    }
    static unsigned n;
    ++n;
    std::string name = cfunc_name(arg(c, 0));
    if (menu_trace_name(name)) {
        bool with_path = name == "LoadLevel" || name == "AddAnim" || name == "StartMusic" ||
                         name == "LoadBack" || name == "PlaySound" || name == "SetStable";
        if (with_path) {
            int index = (name == "AddAnim" || name == "SetStable") ? 1 : 0;
            LOGW("skazki py#%u %s %s", n, name.c_str(), py_arg_string(c, index).c_str());
        } else {
            LOGW("skazki py#%u %s", n, name.c_str());
        }
    } else if (n <= 30 || n % 10000 == 0) {
        LOGW("skazki py#%u %s", n, name.c_str());
    }
    if (name == "LoadBack") {
        uint32_t background = rd32(0x489600);
        LOGW("skazki background before: object=%08x surface=%08x record=%08x name=%08x %08x",
             background, background ? rd32(background) : 0, background ? rd32(background + 8) : 0,
             background ? rd32(background + 0xc) : 0, background ? rd32(background + 0x10) : 0);
        dump_resource_index(py_arg_string(c, 0));
        if (background && !rd32(background) && !rd32(background + 8))
            wr8(background + 0xc, 0);
    }
    fn_1010f790(c);
    if (name == "LoadBack") {
        dump_resource_index(py_arg_string(c, 0));
        LOGW("skazki py#%u LoadBack returned", n);
        dump_menu_background();
    }
}
