// Oscillators use wrapped unsigned phase. All gains and morph weights slew.
#pragma once
#define MM_VOICES 12
#define MM_RING 22050
typedef struct {
    uint32_t phase, inc, off;
    float level, target;
    int key, note, source;
} MmVoice;
static MmVoice mm_v[MM_VOICES];
static int16_t mm_ring[MM_RING][2] PLAT_POOL, mm_echo[12800][2] PLAT_POOL;
static int mm_write, mm_read, mm_delay, mm_filled, mm_echo_count;
static float mm_wave[12][1024] PLAT_POOL, mm_weights[2][6], mm_gain[2], mm_fx, mm_out, mm_air, mm_filter;
static uint32_t mm_noise = 8081, mm_tap_at;
static int mm_tap_interval = 520, mm_tap_count;
static uint32_t mm_anim, mm_position, mm_ending;
static int mm_playing, mm_break, mm_root = 48, mm_voice, mm_armed, mm_connected, mm_speaking, mm_stage;
static int mm_petals[6], mm_hit[12], mm_accent, mm_energy, mm_count[2], mm_pad_active;
static uint8_t *const mm_p = mm_song.p;
static void mm_tables(void) {
    // Each row is a harmonic spectrum. Keep the fundamental audible through small speakers.
    static const int partial[12][12] = {{80, 42, 24, 18, 13, 9, 8, 6, 4, 4, 3, 2},
                                        {95, 9, 15, 4, 3, 8, 6, 4},
                                        {60, 24, 53, 4, 2, 19, 16, 3},
                                        {76, 3, 4, 1, 26, 4, 6, 15, 1, 9},
                                        {99, 49, 23, 11, 3},
                                        {80, 0, 29, 0, 19, 0, 11, 0, 9, 0, 8},
                                        {98, 56, 72, 21, 4, 14},
                                        {90, 72, 11, 16},
                                        {64, 13, 20, 22, 14, 11, 1, 18, 7, 9},
                                        {66, 72, 26, 51, 6, 31, 3, 17, 2, 6},
                                        {82, 66, 42, 28, 22, 13, 5, 8},
                                        {71, 7, 48, 17, 29, 12, 22, 5, 21, 6, 14, 9}};
    static float sine[1024] PLAT_POOL;
    for (int i = 0; i < 1024; i++)
        sine[i] = fm_sinf(i * .00613592315f);
    for (int j = 0; j < 12; j++)
        for (int i = 0; i < 1024; i++) {
            float x = 0;
            for (int h = 0; h < 12; h++)
                x += partial[j][h] * sine[(i * (h + 1)) & 1023];
            if (j == 8)
                x += 24.f * fm_sinf(i * .00613592315f + 1.4f * sine[(3 * i) & 1023]);
            if (j == 11)
                x = 164.f * fm_tanhf(x * .012f);
            mm_wave[j][i] = x * .005f;
        }
}
static void mm_reset_audio(void) {
    memset(mm_v, 0, sizeof(mm_v));
    mm_write = mm_read = mm_filled = mm_delay = mm_echo_count = 0;
    mm_pad_active = mm_energy = mm_accent = 0;
    mm_out = mm_fx = mm_air = mm_filter = 0;
    memset(mm_hit, 0, sizeof(mm_hit));
    memset(mm_petals, 0, sizeof(mm_petals));
}
static void mm_start_voice(int i, int note, int velocity, int key, int src, int length) {
    MmVoice *v = mm_v + i;
    note = clamp(note, 24, 95);
    v->note = note;
    v->key = key;
    v->source = src;
    v->inc =
        (uint32_t)(42852281.f * fm_exp2f((note - 69) / 12.f) * (i < 4 ? 1.f + (i - 1.5f) * .0014f : 1.f));
    v->target = velocity / 127.f;
    v->off = length ? mm_now + length : 0;
    mm_hit[note % 12] = 100;
}
static void mm_pad(int note, int velocity, int length, int src) {
    static const int chord[4] = {0, 7, 15, 22};
    mm_root = clamp(note, 24, 75);
    mm_pad_active = 1;
    for (int i = 0; i < 4; i++)
        mm_start_voice(i, mm_root + chord[i], velocity, -1, src, length);
    mm_count[0]++;
}
static void mm_release(int key) {
    for (int i = 4; i < MM_VOICES; i++)
        if (mm_v[i].key == key)
            mm_v[i].target = 0;
}
static void mm_organ(int note, int velocity, int length, int key, int src) {
    int i = 4;
    for (int j = 5; j < MM_VOICES; j++)
        if (mm_v[j].target + mm_v[j].level < mm_v[i].target + mm_v[i].level)
            i = j;
    mm_start_voice(i, note, velocity, key, src, length);
    mm_accent = 100;
    mm_petals[mm_v[i].note % 6] = 100;
    mm_count[1]++;
}
static int mm_sounding(void) {
    for (int j = 0; j < MM_VOICES; j++)
        if (mm_v[j].target || mm_v[j].level > .0005f)
            return 1;
    return mm_ending || mm_break;
}
static void mm_synth(int32_t *lr, uint32_t n, uint32_t master) {
    for (int k = 0; k < 2; k++) {
        float blend = mm_p[2 + 3 * k] * .01f;
        for (int j = 0; j < 6; j++) {
            float target = (j == mm_p[k * 3] ? 1 - blend : 0) + (j == mm_p[k * 3 + 1] ? blend : 0);
            mm_weights[k][j] += .11f * (target - mm_weights[k][j]);
        }
        mm_gain[k] += .12f * (mm_p[PAD_GAIN + k] * .01f - mm_gain[k]);
    }
    float react = mm_live_voice() ? mm_voice * mm_p[REACTIVE] * .0001f : 0;
    float movement = fm_sinf(mm_anim * .004f), rotor = fm_sinf(mm_anim * .032f);
    float beatPhase = (mm_now - mm_tap_at) * (6.2831853f / mm_tap_interval);
    float vowel = mm_weights[0][2] * .22f * fm_sinf(mm_anim * .0028f);
    float padgain = mm_gain[0] * (1 - .40f * react) * (1 + mm_weights[0][5] * .42f * fm_sinf(beatPhase));
    float orggain =
        mm_gain[1] * (1 - .55f * react) * (1 - .76f * mm_weights[1][5] * (fm_sinf(beatPhase * 2) < -.25f));
    float pan = .19f * movement + .38f * rotor * mm_weights[1][4];
    float fade = mm_ending ? fm_clampf((mm_ending - mm_now) / 1600.f, 0, 1) : 1;
    float outTarget = (mm_break == DISSOLVE ? 0 : fade);
    float wet = .08f + mm_weights[1][1] * .38f + mm_weights[1][3] * .57f;
    for (int i = 0; i < MM_VOICES; i++) {
        MmVoice *v = mm_v + i;
        if (v->off && (int32_t)(mm_now - v->off) >= 0) {
            v->target = 0;
            v->off = 0;
        }
        if (!v->target && v->level < .0005f)
            v->level = 0;
    }
    mm_pad_active = mm_v[0].target > 0;
    for (uint32_t s = 0; s < n; s++) {
        float l = 0, r = 0;
        for (int j = 0; j < MM_VOICES; j++) {
            MmVoice *v = mm_v + j;
            if (!v->target && !v->level)
                continue;
            int k = j >= 4;
            float rate = k ? (v->target ? .009f : .0007f) : (v->target ? .00018f : .00011f);
            v->level += (v->target - v->level) * rate;
            int idx = (v->phase += v->inc) >> 22;
            float wave = 0;
            for (int q = 0; q < 6; q++)
                if (mm_weights[k][q] > .0002f)
                    wave += mm_weights[k][q] * mm_wave[k * 6 + q][idx];
            float x = wave * v->level * (k ? orggain : padgain);
            if (!k)
                x *= 1 + (j & 1 ? vowel : -vowel);
            float balance = k ? pan : (j & 1 ? .29f : -.29f);
            l += x * (1 - balance);
            r += x * (1 + balance);
        }
        if (mm_v[0].level > 0) {
            mm_noise = mm_noise * 1664525u + 1013904223u;
            mm_air += .19f * ((int32_t)mm_noise * (1.f / 2147483648.f) - mm_air);
            mm_filter += .05f * (mm_air - mm_filter);
            float wind = (mm_air - mm_filter) * .24f * mm_weights[0][1] * padgain * mm_v[0].level;
            l += wind;
            r += wind;
        }
        mm_fx += .001f * ((mm_break == FREEZE) - mm_fx);
        mm_out += (outTarget - mm_out) * (mm_break == DISSOLVE ? .00013f : .001f);
        float side[2] = {l, r};
        for (int c = 0; c < 2; c++) {
            float echo = mm_echo_count >= 12800 ? mm_echo[mm_delay][c] / 32768.f : 0;
            float x = side[c] * .26f + echo * wet;
            x = x / (1.f + .7f * fm_fabsf(x));
            mm_echo[mm_delay][c] = (int16_t)(fm_clampf(x, -1, 1) * 31000.f);
            if (mm_break != FREEZE)
                mm_ring[mm_write][c] = (int16_t)(fm_clampf(x, -1, 1) * 31000.f);
            if (mm_fx > .0001f && mm_filled) {
                int a = mm_read % mm_filled,
                    b = (a + mm_filled / 2 + (int)(movement * mm_filled * .006f)) % mm_filled;
                float w = fm_fabsf(2.f * a / mm_filled - 1);
                float freeze = (mm_ring[a][c] * (1 - w) + mm_ring[b][c] * w) / 31000.f;
                x += (freeze - x) * mm_fx;
            }
            *lr++ = (int32_t)(fm_clampf(x, -.98f, .98f) * mm_out * master * 2048.f);
        }
        if (++mm_delay == 12800)
            mm_delay = 0;
        if (mm_energy || l || r || mm_echo_count) {
            if (mm_echo_count < 12800)
                mm_echo_count++;
        }
        if (mm_break != FREEZE) {
            if (++mm_write == MM_RING)
                mm_write = 0;
            if (mm_filled < MM_RING)
                mm_filled++;
        }
        if (++mm_read >= (mm_break == FREEZE && mm_filled ? mm_filled : MM_RING))
            mm_read = 0;
    }
    mm_energy = 0;
    for (int j = 0; j < MM_VOICES; j++)
        mm_energy += mm_v[j].level * 22;
}
