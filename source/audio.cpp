#include "audio.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#include <string>

#if defined(__APPLE__)
    #include <SDL/SDL.h>
#elif defined(__linux__) || defined(__unix__)
    #if __has_include(<SDL/SDL.h>)
        #include <SDL/SDL.h>
    #else
        #include <SDL.h>
    #endif
#else
    #if __has_include(<SDL/SDL.h>)
        #include <SDL/SDL.h>
    #else
        #include <SDL.h>
    #endif
#endif

namespace audio {

struct SoundEffect {
    Uint8* buffer = nullptr;
    Uint32 length = 0;
};

struct ActiveVoice {
    Uint8* buffer = nullptr;
    Uint32 length = 0;
    Uint32 position = 0;
};

static bool g_audio_initialized = false;
static bool g_sound_enabled = true;
static bool g_music_enabled = true;

static SDL_AudioSpec g_audio_spec;
static SoundEffect g_sounds[5];
static SoundEffect g_music;
static Uint32 g_music_position = 0;
static std::vector<ActiveVoice> g_active_voices;

static void audio_callback(void* userdata, Uint8* stream, int len) {
    (void)userdata;
    SDL_memset(stream, 0, len);

    // 1. Loop background music if enabled
    if (g_music_enabled && g_music.buffer && g_music.length > 0) {
        Uint32 needed = (Uint32)len;
        Uint32 written = 0;
        while (written < needed) {
            Uint32 available = g_music.length - g_music_position;
            Uint32 chunk = (needed - written < available) ? (needed - written) : available;
            SDL_MixAudio(stream + written, g_music.buffer + g_music_position, chunk, SDL_MIX_MAXVOLUME / 2);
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
            Uint32 to_mix = (remaining > (Uint32)len) ? (Uint32)len : remaining;

            SDL_MixAudio(stream, voice.buffer + voice.position, to_mix, SDL_MIX_MAXVOLUME);
            voice.position += to_mix;

            if (voice.position >= voice.length) {
                g_active_voices.erase(g_active_voices.begin() + i);
            } else {
                ++i;
            }
        }
    }
}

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
        effect.buffer = (Uint8*)malloc(wave_len > 0 ? wave_len : 1);
        if (effect.buffer) {
            memcpy(effect.buffer, wave_buf, wave_len);
            effect.length = wave_len & ~1u;
        }
        SDL_FreeWAV(wave_buf);
        return effect.buffer != nullptr;
    }

    // Convert audio format to match output
    SDL_AudioCVT cvt;
    if (SDL_BuildAudioCVT(&cvt, wave_spec.format, wave_spec.channels, wave_spec.freq,
                          g_audio_spec.format, g_audio_spec.channels, g_audio_spec.freq) < 0) {
        SDL_FreeWAV(wave_buf);
        return false;
    }

    cvt.len = (int)wave_len;
    cvt.buf = (Uint8*)malloc((size_t)wave_len * (size_t)(cvt.len_mult > 0 ? cvt.len_mult : 1));
    if (!cvt.buf) {
        SDL_FreeWAV(wave_buf);
        return false;
    }
    memcpy(cvt.buf, wave_buf, wave_len);
    SDL_FreeWAV(wave_buf);

    if (SDL_ConvertAudio(&cvt) < 0 || cvt.len_cvt <= 0) {
        free(cvt.buf);
        return false;
    }

    effect.buffer = cvt.buf;
    // len_cvt is the exact converted size; keep it sample-aligned (16-bit mono output)
    effect.length = (Uint32)cvt.len_cvt & ~1u;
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

bool init() {
    load_preferences();

    SDL_AudioSpec wanted;
    wanted.freq = 22050;
    wanted.format = AUDIO_S16SYS;
    wanted.channels = 1;
    wanted.samples = 1024;
    wanted.callback = audio_callback;
    wanted.userdata = nullptr;

    if (SDL_OpenAudio(&wanted, &g_audio_spec) < 0) {
        // Audio might fail in headless CI environments - don't crash
        g_audio_initialized = false;
        return false;
    }

    g_audio_initialized = true;

    // Load sound effects
    load_sound_wav(resolve_sound_path("clickButton.wav").c_str(), g_sounds[SOUND_CLICK]);
    load_sound_wav(resolve_sound_path("right.wav").c_str(), g_sounds[SOUND_RIGHT]);
    load_sound_wav(resolve_sound_path("wrong.wav").c_str(), g_sounds[SOUND_WRONG]);
    load_sound_wav(resolve_sound_path("end.wav").c_str(), g_sounds[SOUND_WIN]);
    load_sound_wav(resolve_sound_path("changeSkin.wav").c_str(), g_sounds[SOUND_CHANGE]);

    // Load background music
    load_sound_wav(resolve_sound_path("music.wav").c_str(), g_music);
    g_music_position = 0;

    SDL_PauseAudio(0);
    return true;
}

void quit() {
    if (!g_audio_initialized) return;

    SDL_PauseAudio(1);
    SDL_CloseAudio();

    for (int i = 0; i < 5; ++i) {
        if (g_sounds[i].buffer) {
            free(g_sounds[i].buffer);
            g_sounds[i].buffer = nullptr;
        }
    }
    if (g_music.buffer) {
        free(g_music.buffer);
        g_music.buffer = nullptr;
    }
    g_music.length = 0;
    g_music_position = 0;
    g_active_voices.clear();
    g_audio_initialized = false;
}

void play_sound(SoundId id) {
    if (!g_audio_initialized || !g_sound_enabled) return;
    if (id < 0 || id >= 5) return;
    if (!g_sounds[id].buffer || g_sounds[id].length == 0) return;

    SDL_LockAudio();
    ActiveVoice v;
    v.buffer = g_sounds[id].buffer;
    v.length = g_sounds[id].length;
    v.position = 0;
    g_active_voices.push_back(v);
    SDL_UnlockAudio();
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
