#pragma once

struct X86;

#ifdef __cplusplus
extern "C" {
#endif

// Skip the original AVI decoder and return the same post-playback engine state
// without displaying a movie.
void skazki_StartAvi_native(struct X86 *c);
#define FN_00406b90 skazki_StartAvi_native

// Keep the legacy movie branch inactive when videos are skipped.
void skazki_movie_pump_native(struct X86 *c);
#define FN_0040c0a0 skazki_movie_pump_native

// Accelerate plain same-format SDL blits; complex conversions stay in SDL.
void skazki_sdl_lower_blit(struct X86 *c);
#define FN_1001fe50 skazki_sdl_lower_blit

// Decode the engine's RLE animation frames and ordered alpha natively.
void skazki_rle_blit(struct X86 *c);
#define FN_004140b0 skazki_rle_blit

#ifdef __cplusplus
}
#endif
