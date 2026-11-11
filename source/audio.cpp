#include "audio.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#include <string>

#include <SDL3/SDL.h>

namespace audio {

static constexpr int SOUND_COUNT = 5;
static constexpr int MIX_CHUNK_BYTES = 4096;

struct SoundEffect {
    Uint8* buffer = nullptr;   // allocated by SDL (SDL_free)
    Uint32 length = 0;
};

struct ActiveVoice {
    const Uint8* buffer = nullptr;
    Uint32 length = 0;
    Uint32 position = 0;
};

static bool g_audio_initialized = false;
static bool g_sound_enabled = true;
static bool g_music_enabled = true;

// Everything is converted once at load time to this format; SDL converts it to the device format.
static const SDL_AudioSpec g_audio_spec = { SDL_AUDIO_S16, 1, 22050 };
static SDL_AudioStream* g_stream = nullptr;
static SDL_Mutex* g_mutex = nullptr;      // protects g_active_voices and g_music_position

static SoundEffect g_sounds[SOUND_COUNT];
static SoundEffect g_music;
static Uint32 g_music_position = 0;
static std::vector<ActiveVoice> g_active_voices;

// Mixes `len` bytes of music + sound effects into `out` (already zeroed). Mutex must be held.
static void mix_chunk(Uint8* out, Uint32 len) {
    // 1. Loop background music if enabled
    if (g_music_enabled && g_music.buffer && g_music.length > 0) {
        Uint32 written = 0;
        while (written < len) {
            Uint32 available = g_music.length - g_music_position;
            Uint32 chunk = (len - written < available) ? (len - written) : available;
            SDL_MixAudio(out + written, g_music.buffer + g_music_position, g_audio_spec.format, chunk, 0.5f);
            g_music_position += chunk;
            written += chunk;
            if (g_music_position >= g_music.length) {
                g_music_position = 0;
            }
        }
    }

    // 2. Mix sound effects if enabled
    if (g_sound_enabled) {
        for (size_t i = 0; i < g_active_voices.size(); ) {
            ActiveVoice& voice = g_active_voices[i];
            Uint32 remaining = voice.length - voice.position;
            Uint32 to_mix = (remaining > len) ? len : remaining;

            SDL_MixAudio(out, voice.buffer + voice.position, g_audio_spec.format, to_mix, 1.0f);
            voice.position += to_mix;

            if (voice.position >= voice.length) {
                g_active_voices.erase(g_active_voices.begin() + i);
            } else {
                ++i;
            }
        }
    }
}

// Called by SDL (audio thread) whenever the device needs more data.
static void SDLCALL audio_callback(void* userdata, SDL_AudioStream* stream, int additional_amount, int total_amount) {
    (void)userdata;
    (void)total_amount;

    Uint8 chunk[MIX_CHUNK_BYTES];
    while (additional_amount > 0) {
        Uint32 len = (additional_amount > MIX_CHUNK_BYTES) ? MIX_CHUNK_BYTES : (Uint32)additional_amount;
        len &= ~1u; // whole 16-bit samples
        if (len == 0) break;
        SDL_memset(chunk, 0, len);

        SDL_LockMutex(g_mutex);
        mix_chunk(chunk, len);
        SDL_UnlockMutex(g_mutex);

        if (!SDL_PutAudioStreamData(stream, chunk, (int)len)) break;
        additional_amount -= (int)len;
    }
}

// Loads a WAV file and converts it to g_audio_spec.
static bool load_sound_wav(const char* filepath, SoundEffect& effect) {
    SDL_AudioSpec wave_spec;
    Uint32 wave_len = 0;
    Uint8* wave_buf = nullptr;

    if (!SDL_LoadWAV(filepath, &wave_spec, &wave_buf, &wave_len)) {
        return false;
    }

    if (wave_spec.format == g_audio_spec.format &&
        wave_spec.channels == g_audio_spec.channels &&
        wave_spec.freq == g_audio_spec.freq) {
        effect.buffer = wave_buf;
        effect.length = wave_len & ~1u;
        return effect.length > 0;
    }

    Uint8* converted = nullptr;
    int converted_len = 0;
    bool ok = SDL_ConvertAudioSamples(&wave_spec, wave_buf, (int)wave_len, &g_audio_spec, &converted, &converted_len);
    SDL_free(wave_buf);
    if (!ok || !converted) {
        return false;
    }

    effect.buffer = converted;
    effect.length = (Uint32)converted_len & ~1u;
    return effect.length > 0;
}

static std::string resolve_sound_path(const char* name) {
    const char* candidates[] = {
        "assets/sounds/",
        "assets/",
        "sound/",
        ""
    };
    for (const char* prefix : candidates) {
        std::string p = std::string(prefix) + name;
        FILE* f = fopen(p.c_str(), "rb");
        if (f) {
            fclose(f);
            return p;
        }
    }
    return std::string("assets/sounds/") + name;
}

static void free_sounds() {
    for (int i = 0; i < SOUND_COUNT; ++i) {
        SDL_free(g_sounds[i].buffer);
        g_sounds[i] = SoundEffect();
    }
    SDL_free(g_music.buffer);
    g_music = SoundEffect();
    g_music_position = 0;
}

bool init() {
    load_preferences();

    g_mutex = SDL_CreateMutex();
    if (!g_mutex) {
        return false;
    }

    // Load sound effects and background music (done before the device starts pulling data)
    load_sound_wav(resolve_sound_path("clickButton.wav").c_str(), g_sounds[SOUND_CLICK]);
    load_sound_wav(resolve_sound_path("right.wav").c_str(), g_sounds[SOUND_RIGHT]);
    load_sound_wav(resolve_sound_path("wrong.wav").c_str(), g_sounds[SOUND_WRONG]);
    load_sound_wav(resolve_sound_path("end.wav").c_str(), g_sounds[SOUND_WIN]);
    load_sound_wav(resolve_sound_path("changeSkin.wav").c_str(), g_sounds[SOUND_CHANGE]);
    load_sound_wav(resolve_sound_path("music.wav").c_str(), g_music);
    g_music_position = 0;

    g_stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &g_audio_spec, audio_callback, nullptr);
    if (!g_stream) {
        // Audio might fail in headless CI environments - don't crash
        free_sounds();
        SDL_DestroyMutex(g_mutex);
        g_mutex = nullptr;
        g_audio_initialized = false;
        return false;
    }

    g_audio_initialized = true;
    SDL_ResumeAudioStreamDevice(g_stream);
    return true;
}

void quit() {
    if (!g_audio_initialized) return;

    // Destroying the stream closes the device and stops the callback thread
    SDL_DestroyAudioStream(g_stream);
    g_stream = nullptr;

    g_active_voices.clear();
    free_sounds();
    SDL_DestroyMutex(g_mutex);
    g_mutex = nullptr;
    g_audio_initialized = false;
}
void play_sound(SoundId id) {
    if (!g_audio_initialized || !g_sound_enabled) return;
    if (id < 0 || id >= SOUND_COUNT) return;
    if (!g_sounds[id].buffer || g_sounds[id].length == 0) return;

    ActiveVoice v;
    v.buffer = g_sounds[id].buffer;
    v.length = g_sounds[id].length;
    v.position = 0;
    SDL_LockMutex(g_mutex);
    g_active_voices.push_back(v);
    SDL_UnlockMutex(g_mutex);
}

void set_sound_enabled(bool enabled) {
    g_sound_enabled = enabled;
    save_preferences();
}

bool is_sound_enabled() {
    return g_sound_enabled;
}

void set_music_enabled(bool enabled) {
    g_music_enabled = enabled;
    save_preferences();
}

bool is_music_enabled() {
    return g_music_enabled;
}

void toggle_sound() {
    set_sound_enabled(!g_sound_enabled);
}

void toggle_music() {
    set_music_enabled(!g_music_enabled);
}

void load_preferences() {
    FILE* f = fopen("preferences.txt", "r");
    if (!f) f = fopen("assets/preferences.txt", "r");
    if (f) {
        int m = 1, s = 1;
        if (fscanf(f, "%d %d", &m, &s) == 2) {
            g_music_enabled = (m != 0);
            g_sound_enabled = (s != 0);
        }
        fclose(f);
    }
}

void save_preferences() {
    FILE* f = fopen("preferences.txt", "w");
    if (f) {
        fprintf(f, "%d %d\n", g_music_enabled ? 1 : 0, g_sound_enabled ? 1 : 0);
        fclose(f);
    }
}

} // namespace audio
