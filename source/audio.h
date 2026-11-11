#ifndef AUDIO_H
#define AUDIO_H

namespace audio {

enum SoundId {
    SOUND_CLICK,
    SOUND_RIGHT,
    SOUND_WRONG,
    SOUND_WIN,
    SOUND_CHANGE
};

bool init();
void quit();

void play_sound(SoundId id);

void set_sound_enabled(bool enabled);
bool is_sound_enabled();

void set_music_enabled(bool enabled);
bool is_music_enabled();

void toggle_sound();
void toggle_music();

void load_preferences();
void save_preferences();

} // namespace audio

#endif // AUDIO_H
