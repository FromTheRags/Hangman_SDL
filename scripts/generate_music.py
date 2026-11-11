import wave
import math
import struct
import os
import random

SAMPLE_RATE = 22050
BPM = 116
BEAT_LEN = 60.0 / BPM
BAR_LEN = BEAT_LEN * 4.0
TOTAL_BARS = 16
TOTAL_DURATION = BAR_LEN * TOTAL_BARS
TOTAL_SAMPLES = int(TOTAL_DURATION * SAMPLE_RATE)

def midi_to_freq(m):
    return 440.0 * (2.0 ** ((m - 69) / 12.0))

# Note definitions
C3, D3, E3, F3, G3, A3, B3 = 48, 50, 52, 53, 55, 57, 59
C4, D4, E4, F4, G4, A4, B4 = 60, 62, 64, 65, 67, 69, 71
C5, D5, E5, F5, G5, A5, B5 = 72, 74, 76, 77, 79, 81, 83

CHORDS = [
    # Bars 1-4
    (C3, [C4, E4, G4]),
    (G3, [B3, D4, G4]),
    (A3, [C4, E4, A4]),
    (F3, [A3, C4, F4]),
    # Bars 5-8
    (C3, [C4, E4, G4]),
    (G3, [B3, D4, G4]),
    (F3, [A3, C4, F4]),
    (G3, [B3, D4, G4]),
    # Bars 9-12
    (A3, [C4, E4, A4]),
    (E3, [B3, E4, G4]),
    (F3, [A3, C4, F4]),
    (C3, [C4, E4, G4]),
    # Bars 13-16
    (D3, [A3, D4, F4]),
    (F3, [A3, C4, F4]),
    (G3, [B3, D4, G4]),
    (G3, [B3, D4, F4])
]

# Melody: (bar_idx, beat_offset, duration_beats, midi_pitch)
MELODY = [
    # Bars 1-4: Cheerful opening theme
    (0, 0.0, 1.0, E5), (0, 1.0, 0.5, G5), (0, 1.5, 0.5, E5), (0, 2.0, 1.0, D5), (0, 3.0, 1.0, C5),
    (1, 0.0, 1.5, D5), (1, 1.5, 0.5, E5), (1, 2.0, 2.0, D5),
    (2, 0.0, 1.0, C5), (2, 1.0, 0.5, D5), (2, 1.5, 0.5, E5), (2, 2.0, 1.0, G5), (2, 3.0, 1.0, E5),
    (3, 0.0, 1.5, D5), (3, 1.5, 0.5, C5), (3, 2.0, 2.0, C5),

    # Bars 5-8: Variation & ascent
    (4, 0.0, 1.0, E5), (4, 1.0, 0.5, G5), (4, 1.5, 0.5, A5), (4, 2.0, 1.0, G5), (4, 3.0, 1.0, E5),
    (5, 0.0, 1.5, D5), (5, 1.5, 0.5, E5), (5, 2.0, 2.0, D5),
    (6, 0.0, 1.0, A5), (6, 1.0, 0.5, G5), (6, 1.5, 0.5, F5), (6, 2.0, 1.0, E5), (6, 3.0, 1.0, D5),
    (7, 0.0, 1.5, E5), (7, 1.5, 0.5, D5), (7, 2.0, 2.0, D5),

    # Bars 9-12: Mellow reflective bridge
    (8, 0.0, 1.5, C5), (8, 1.5, 0.5, D5), (8, 2.0, 1.0, E5), (8, 3.0, 1.0, A4),
    (9, 0.0, 2.0, B4), (9, 2.0, 2.0, G4),
    (10, 0.0, 1.0, A4), (10, 1.0, 0.5, C5), (10, 1.5, 0.5, D5), (10, 2.0, 1.0, E5), (10, 3.0, 1.0, G5),
    (11, 0.0, 3.0, E5), (11, 3.0, 1.0, D5),

    # Bars 13-16: Resolving flourish leading back into bar 1
    (12, 0.0, 1.0, F5), (12, 1.0, 0.5, E5), (12, 1.5, 0.5, D5), (12, 2.0, 2.0, F5),
    (13, 0.0, 1.0, A5), (13, 1.0, 0.5, G5), (13, 1.5, 0.5, F5), (13, 2.0, 2.0, E5),
    (14, 0.0, 1.0, D5), (14, 1.0, 0.5, E5), (14, 1.5, 0.5, F5), (14, 2.0, 1.0, G5), (14, 3.0, 1.0, B4),
    (15, 0.0, 2.5, C5), (15, 2.5, 0.5, D5), (15, 3.0, 1.0, D5)
]

def synthesize():
    samples = [0.0] * TOTAL_SAMPLES

    # 1. BASS LAYER
    for bar_idx in range(TOTAL_BARS):
        root_pitch, _ = CHORDS[bar_idx]
        freq = midi_to_freq(root_pitch)
        bar_start_s = int(bar_idx * BAR_LEN * SAMPLE_RATE)

        # 4 bass notes per bar on beats 1, 2, 3, 4
        for beat in range(4):
            note_start = bar_start_s + int(beat * BEAT_LEN * SAMPLE_RATE)
            note_len = int(BEAT_LEN * 0.85 * SAMPLE_RATE)
            f_current = freq if beat != 2 else freq * (1.5 if (bar_idx % 2 == 1) else 1.0)

            for i in range(note_len):
                idx = (note_start + i) % TOTAL_SAMPLES
                t = i / float(SAMPLE_RATE)
                env = math.exp(-t * 5.0)
                # Pure warm sine + 2nd harmonic
                val = (math.sin(2.0 * math.pi * f_current * t) * 0.7 +
                       math.sin(4.0 * math.pi * f_current * t) * 0.3) * env * 0.28
                samples[idx] += val

    # 2. CHORD ARPEGGIO LAYER (Sweet marimba / music box timbre)
    for bar_idx in range(TOTAL_BARS):
        _, triad = CHORDS[bar_idx]
        bar_start_s = int(bar_idx * BAR_LEN * SAMPLE_RATE)

        # 8 eighth notes per bar
        for step in range(8):
            note_start = bar_start_s + int(step * (BEAT_LEN / 2.0) * SAMPLE_RATE)
            note_len = int((BEAT_LEN * 0.9) * SAMPLE_RATE)
            pitch = triad[step % len(triad)]
            freq = midi_to_freq(pitch)

            for i in range(note_len):
                idx = (note_start + i) % TOTAL_SAMPLES
                t = i / float(SAMPLE_RATE)
                env = math.exp(-t * 8.0)
                # Triangle wave-like blend with soft harmonics
                val = (math.sin(2.0 * math.pi * freq * t) * 0.6 +
                       math.sin(6.0 * math.pi * freq * t) * 0.2 +
                       math.sin(10.0 * math.pi * freq * t) * 0.1) * env * 0.16
                samples[idx] += val

    # 3. LEAD MELODY LAYER (Warm flute/synth with gentle vibrato and soft envelope)
    for bar_idx, beat_offset, dur_beats, pitch in MELODY:
        start_sec = bar_idx * BAR_LEN + beat_offset * BEAT_LEN
        dur_sec = dur_beats * BEAT_LEN
        start_s = int(start_sec * SAMPLE_RATE)
        dur_s = int(dur_sec * SAMPLE_RATE)
        freq = midi_to_freq(pitch)

        attack_s = int(min(0.04, dur_sec * 0.1) * SAMPLE_RATE)
        decay_s = int(dur_sec * 0.9 * SAMPLE_RATE)

        for i in range(dur_s):
            idx = (start_s + i) % TOTAL_SAMPLES
            t = i / float(SAMPLE_RATE)

            # Attack / decay envelope
            if i < attack_s:
                env = (i / float(attack_s))
            else:
                env = max(0.0, 1.0 - (i - attack_s) / float(decay_s)) ** 0.85

            # Subtle musical vibrato (5 Hz)
            vib = math.sin(2.0 * math.pi * 5.2 * t) * 0.008
            cur_f = freq * (1.0 + vib)

            # Warm bell/flute timbre
            val = (math.sin(2.0 * math.pi * cur_f * t) * 0.65 +
                   math.sin(4.0 * math.pi * cur_f * t) * 0.22 +
                   math.sin(6.0 * math.pi * cur_f * t) * 0.08) * env * 0.32
            samples[idx] += val

    # 4. LIGHT RHYTHM PERCUSSION (Chic arcade hi-hat + soft kick)
    random.seed(42)
    for bar_idx in range(TOTAL_BARS):
        bar_start_s = int(bar_idx * BAR_LEN * SAMPLE_RATE)

        # Kick on beat 1 and 3
        for beat in (0, 2):
            k_start = bar_start_s + int(beat * BEAT_LEN * SAMPLE_RATE)
            k_len = int(0.12 * SAMPLE_RATE)
            for i in range(k_len):
                idx = (k_start + i) % TOTAL_SAMPLES
                t = i / float(SAMPLE_RATE)
                f_sweep = 120.0 * math.exp(-t * 30.0) + 40.0
                env = math.exp(-t * 22.0)
                samples[idx] += math.sin(2.0 * math.pi * f_sweep * t) * env * 0.22

        # Hi-hat on every 8th note
        for step in range(8):
            h_start = bar_start_s + int(step * (BEAT_LEN / 2.0) * SAMPLE_RATE)
            h_len = int(0.035 * SAMPLE_RATE)
            for i in range(h_len):
                idx = (h_start + i) % TOTAL_SAMPLES
                t = i / float(SAMPLE_RATE)
                env = math.exp(-t * 80.0)
                noise = (random.random() * 2.0 - 1.0)
                samples[idx] += noise * env * 0.05

    # Master normalization to avoid any digital clipping
    max_amp = max(abs(s) for s in samples)
    if max_amp > 0.001:
        gain = 0.88 / max_amp
        samples = [s * gain for s in samples]

    # Convert to 16-bit signed PCM
    pcm_data = bytearray()
    for s in samples:
        int_val = int(s * 32767.0)
        int_val = max(-32768, min(32767, int_val))
        pcm_data.extend(struct.pack('<h', int_val))

    # Save to all sound folders
    target_dirs = [
        'assets/sounds',
        'assets',
        'sound',
        'cmake-build-debug-mingw/assets/sounds',
        'cmake-build-debug-mingw/assets'
    ]

    for d in target_dirs:
        os.makedirs(d, exist_ok=True)
        out_path = os.path.join(d, 'music.wav')
        with wave.open(out_path, 'wb') as wf:
            wf.setnchannels(1)
            wf.setsampwidth(2)
            wf.setframerate(SAMPLE_RATE)
            wf.writeframes(pcm_data)
        print(f"Saved: {out_path} ({len(pcm_data)} bytes, {TOTAL_DURATION:.1f}s loop)")

if __name__ == '__main__':
    synthesize()
