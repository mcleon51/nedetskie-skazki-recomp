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

// Native object-name lookup used by the engine's input/script dispatch.
void skazki_lookup_named_native(struct X86 *c);
#define FN_0040a180 skazki_lookup_named_native

// Native FMOD channel-position and callback walk, used for every mixed block.
void skazki_fmod_mix_walk_native(struct X86 *c);
#define FN_1009f561 skazki_fmod_mix_walk_native

// Optional low-volume trace of the engine commands reached by Python scripts.
void skazki_probe_callobject(struct X86 *c);
#define FN_1010f790 skazki_probe_callobject

#ifdef __cplusplus
}
#endif
