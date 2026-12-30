#pragma once
#include "art.h"
#define MM_BG RGB(6, 2, 16)
#define MM_INK RGB(241, 231, 255)
#define MM_LILAC RGB(186, 151, 248)
#define MM_AQUA RGB(84, 224, 232)
#define MM_GOLD RGB(243, 206, 130)
static uint16_t mm_map[12];
static int mm_row, mm_scene, mm_light[4], mm_burst, mm_last_scene = -1;
static int mm_text(int x, int y, const char *s, uint16_t color) {
    return cv_text(x, y - mm_row, &FONT_XS, s, color);
}
static void mm_num(int x, int y, int n) {
    char b[15];
    int i = 14, neg = n < 0;
    b[i] = 0;
    if (neg)
        n = -n;
    do {
        b[--i] = '0' + n % 10;
        n /= 10;
    } while (n);
    if (neg)
        b[--i] = '-';
    mm_text(x, y, b + i, MM_INK);
}
static void mm_label(int y, const char *s, int n) {
    mm_text(12, y, s, MM_LILAC);
    mm_num(154, y, n);
}
static void mm_spark(int x, int y, int level, uint16_t color) {
    if (level <= 0)
        return;
    int r = 1 + level / 16;
    cv_line(x - r, y - mm_row, x + r, y - mm_row, color);
    cv_line(x, y - r - mm_row, x, y + r - mm_row, color);
    cv_rect(x - 1, y - 1 - mm_row, 3, 3, MM_INK);
}
// Add light directly to the existing enamel, retaining the painted edges.
static void mm_glow(int cx, int cy, int radius, int strength, uint16_t tint) {
    if (strength <= 0 || cy + radius < mm_row || cy - radius >= mm_row + 120)
        return;
    int rr = radius * radius;
    for (int y = clamp(cy - radius - mm_row, 0, 119); y <= clamp(cy + radius - mm_row, 0, 119); y++) {
        int dy = y + mm_row - cy;
        for (int x = cx - radius; x <= cx + radius; x++) {
            int dx = x - cx, d = rr - dy * dy - dx * dx;
            if (d <= 0 || x < 0 || x >= 240)
                continue;
            int alpha = d * strength / rr;
            uint16_t *pixel = cv_px + 240 * y + x, base = swap16(*pixel);
            int r = clamp((base >> 11) + (tint >> 11) * alpha / 100, 0, 31);
            int g = clamp(((base >> 5) & 63) + ((tint >> 5) & 63) * alpha / 100, 0, 63);
            int b = clamp((base & 31) + (tint & 31) * alpha / 100, 0, 31);
            *pixel = swap16((r << 11) | (g << 5) | b);
        }
    }
}
static void mm_sprite(int left, int top, int w, int h, const uint8_t *data, const uint16_t *pal) {
    int begin = clamp(mm_row - top, 0, h), end = clamp(mm_row + 120 - top, 0, h);
    for (int y = begin; y < end; y++) {
        uint16_t *dst = cv_px + (y + top - mm_row) * 240 + left;
        for (int x = 0; x < w; x++)
            dst[x] = swap16(pal[data[y * w + x]]);
    }
}
#define MM_DRAW(name, x, y)                                                                                \
    mm_sprite(x, y, sizeof(mm_##name[0]), sizeof(mm_##name) / sizeof(mm_##name[0]), &mm_##name[0][0],      \
              mm_##name##_pal)
static void mm_orbit(int x, int y, int r, int n, int level, float offset, uint16_t c) {
    for (int j = 0; j < n; j++) {
        float a = offset + j * 6.2831853f / n;
        int dx = (int)(fm_cosf(a) * r), dy = (int)(fm_sinf(a) * r);
        mm_spark(x + dx, y + dy, level, c);
    }
}
static void mm_paint(void) {
    int pad = mm_light[0], organ = mm_light[1], beat = mm_light[2], voice = mm_light[3];
    int power = clamp(pad + organ + beat + voice, 0, 100);
    float t = mm_anim * .001f;
    int y = 120 - mm_row;
    switch (mm_scene) {
    case 0:
        MM_DRAW(circle, 6, 6);
        mm_orbit(120, 55, 23, 6, beat, t * .5f, MM_AQUA);
        // The four pitches travel between seven leaves. Each organ
        // pitch class illuminates one of the six open flowers.
        {
            static const int leaf[][2] = {{43, 165}, {61, 141}, {39, 130}, {60, 116},
                                          {40, 103}, {58, 85},  {53, 70}};
            static const int flower[][2] = {{177, 151}, {195, 138}, {176, 128},
                                            {194, 114}, {176, 103}, {192, 91}};
            for (int i = 0; i < 4; i++) {
                int n = (mm_root + 2 * i) % 7;
                int gleam = pad * (68 + (int)(25 * fm_sinf(t * 2 + i * 1.6f))) / 100;
                mm_glow(leaf[n][0], leaf[n][1], 12, gleam, MM_GOLD);
            }
            for (int i = 0; i < 6; i++)
                mm_glow(flower[i][0], flower[i][1], 11, mm_petals[i] * organ / 100, MM_AQUA);
            mm_glow(120, 125, 16, pad / 2 + organ / 2, MM_LILAC);
        }
        mm_orbit(120, 188, 7 + voice / 12, 8, voice, t, MM_AQUA);
        break;
    case 1:
        MM_DRAW(sigil, 27, 27);
        {
            int cover = clamp(88 - (int)(mm_anim % 10000) / 24 - power / 2, 0, 88);
            cv_rect(27, 27 - mm_row, 186, cover, MM_BG);
            cv_rect(27, 213 - cover - mm_row, 186, cover, MM_BG);
        }
        mm_orbit(120, 120, 100 + power / 10, 12, 20 + power / 2, t * .11f, MM_LILAC);
        break;
    case 2:
        MM_DRAW(eye, 6, 21);
        mm_glow(120, 120, 42, voice / 2, MM_LILAC);
        mm_orbit(120, 120, 16 + voice / 4, 16, 30 + power / 2, t * .35f, MM_AQUA);
        mm_orbit(120, 120, 46 + pad / 5, 8, organ, t * .18f, MM_GOLD);
        break;
    case 3: {
        float angle = t * .29f + beat * .007f;
        int a = fm_cosf(angle) * 1024, b = fm_sinf(angle) * 1024;
        for (int j = -75; j < 75; j++)
            if (y + j >= 0 && y + j < 120) {
                int u = -75 * a + b * j, v = 75 * b + a * j;
                for (int i = -75; i < 75; i++, u += a, v -= b)
                    if (i * i + j * j < 5400)
                        cv_px[(y + j) * 240 + 120 + i] =
                            swap16(mm_spiral_pal[mm_spiral[75 + (v >> 10)][75 + (u >> 10)]]);
            }
        for (int j = 0; j < 5; j++)
            mm_orbit(120, 120, 80 + j * 8, 6, 12 + power / 2, angle + j * .16f, j & 1 ? MM_AQUA : MM_LILAC);
        break;
    }
    case 4:
        MM_DRAW(olive, 14, 11);
        MM_DRAW(delphinium, 160, 11);
        for (int j = 0; j < 8; j++) {
            mm_glow(35 + (j & 1) * 32, 192 - j * 22, 18, pad * (60 + (int)(35 * fm_sinf(3 * t - j))) / 100,
                    MM_GOLD);
            mm_glow(176 + (j & 1) * 30, 179 - j * 20, 17, organ, MM_LILAC);
        }
        for (int j = 0; j < 32; j++)
            mm_spark(120 + (int)(fm_sinf(j * .38f + t) * 20), 20 + j * 6, voice / 2 + beat / 3, MM_AQUA);
        break;
    case 5: {
        int prev = -1, px = 0, py = 0;
        for (int i = 0; i < 12; i++) {
            float a = i * .523599f - 1.5708f + t * .08f;
            int r = 79 + (i % 3) * 12;
            int x = 120 + (int)(fm_cosf(a) * r), yy = y + (int)(fm_sinf(a) * r);
            int light = mm_hit[i] * power / 100 + clamp(mm_map[i], 0, 32);
            if (light) {
                if (prev >= 0)
                    cv_line(px, py, x, yy, MM_LILAC);
                cv_line(120, y, x, yy, MM_AQUA);
                prev = i;
                px = x;
                py = yy;
            }
            mm_spark(x, yy + mm_row, 20 + light, i & 1 ? MM_GOLD : MM_AQUA);
        }
        mm_orbit(120, 120, 25 + voice / 3, 6, 20 + power / 2, t * .3f, MM_LILAC);
        break;
    }
    }
    mm_spark(120, mm_scene ? 120 : 124, power + mm_burst, MM_GOLD);
    if (mm_break || mm_ending || mm_record || mm_overflow) {
        const char *labels[] = {"LIVE", "SUSPEND", "DISSOLVE", "FREEZE"};
        cv_rect(65, 4 - mm_row, 110, 17, MM_BG);
        mm_text(82, 6,
                mm_overflow ? "TAKE FULL"
                : mm_ending ? "ENDING"
                : mm_break  ? labels[mm_break]
                            : "RECORDING",
                MM_GOLD);
    }
    if (mm_connected)
        mm_text(4, 220, mm_armed ? "IN" : "EYE", MM_AQUA);
    if (mm_dirty)
        mm_text(224, 220, "*", MM_GOLD);
}
static const char *mm_value(int id) {
    int v = mm_p[id];
    static const char *mode[] = {"Extension", "Stab", "Melody"},
                      *timing[] = {"Pause", "Continue", "Next cue"},
                      *breaks[] = {"Suspend", "Dissolve", "Freeze"};
    if (id == PAD_A || id == PAD_B)
        return mm_pad_names[v];
    if (id == ORG_A || id == ORG_B)
        return mm_org_names[v];
    if (id == MODE)
        return mode[v];
    if (id == SCENE)
        return mm_scenes[v];
    if (id == TIMING)
        return timing[v];
    if (id == BREAK_TYPE)
        return breaks[v];
    return 0;
}
static void mm_screen(void) {
    static const char *pages[] = {"Stage",   "Sequencer",  "Event editor",
                                  "Library", "Visual mix", "Replace passage"};
    if (mm_page == STAGE)
        mm_paint();
    else {
        cv_text(12, 9 - mm_row, &FONT_M, pages[mm_page], MM_INK);
        mm_text(163, 16, mm_dirty ? "UNSAVED" : "SAVED", MM_GOLD);
        cv_rect(12, 40 - mm_row, 216, 1, MM_LILAC);
        if (mm_page == GRID) {
            MmStep *t = &mm_song.grid[mm_lane][mm_step];
            mm_text(12, 48, mm_lane ? "Organ" : "Pad", MM_AQUA);
            mm_text(69, 48, "Page", MM_LILAC);
            mm_num(96, 48, 1 + mm_step / 16);
            mm_text(130, 48, "Loop", MM_LILAC);
            mm_num(169, 48, mm_p[PAD_LEN + mm_lane]);
            mm_text(201, 48, mm_p[GRID_ON] ? "ON" : "OFF", MM_AQUA);
            for (int i = 0; i < 16; i++) {
                int x = 12 + i * 13, j = mm_step / 16 * 16 + i;
                cv_rect(x, 72 - mm_row, 11, 18,
                        mm_song.grid[mm_lane][j].velocity ? MM_LILAC : RGB(45, 32, 68));
                if (j == mm_step)
                    cv_rect(x, 66 - mm_row, 11, 3, MM_GOLD);
                if (mm_playing && j == mm_last_step[mm_lane] % mm_p[PAD_LEN + mm_lane])
                    cv_rect(x, 94 - mm_row, 11, 3, MM_AQUA);
            }
            mm_label(100, "Step", mm_step + 1);
            mm_label(125, "1   Pitch", t->note);
            mm_label(144, "2   Strength", t->velocity);
            mm_label(163, "3   Gate %", t->length);
            mm_label(182, "4   Shift %", t->shift);
            mm_text(12, 212, "ALGO  Part     PRESET  Length", MM_AQUA);
        } else if (mm_page == LIBRARY) {
            mm_label(60, "Select slot", mm_library + 1);
            if (mm_library < 8) {
                plat_file_t f = mm_file(mm_library);
                mm_text(12, 84, plat_file_size(&f) > 0 ? "User score" : "Empty slot", MM_GOLD);
            } else
                mm_text(12, 84,
                        mm_library == 8   ? "New score"
                        : mm_library == 9 ? "Study I"
                                          : "Study II",
                        MM_GOLD);
            mm_label(128, "Events in memory", mm_song.count);
            mm_label(152, "Revision", mm_song.revision);
            mm_text(12, 190, "ARP   Open      SAVE   Write", MM_AQUA);
        } else if (mm_page == MIXER) {
            mm_text(12, 55, mm_scenes[mm_p[SCENE]], MM_AQUA);
            static const char *inputs[] = {"1   Pad", "2   Organ", "3   Pulse", "4   Voice"};
            for (int j = 0; j < 4; j++) {
                int value = mm_p[MIX + 4 * mm_p[SCENE] + j];
                mm_label(80 + j * 34, inputs[j], value);
                cv_rect(12, 97 + j * 34 - mm_row, value * 2, 2, MM_LILAC);
            }
        } else {
            mm_text(12, 50, mm_layer ? "Generated" : "Performed", MM_AQUA);
            if (mm_page == PUNCH) {
                mm_label(82, "From ms", mm_from);
                mm_label(127, "To ms", mm_to);
                mm_text(12, 184, "REC   Replace     FX   Undo", MM_GOLD);
            } else if (mm_event < mm_song.count) {
                MmEvent *e = &mm_song.ev[mm_event];
                static const char *types[] = {"Pad", "Organ", "Control", "Section", "Release", "Vocal cue"};
                mm_text(122, 50, types[e->kind], MM_INK);
                mm_num(195, 50, mm_event + 1);
                mm_label(72, "Phrase", e->phrase);
                mm_label(92, "1   Start ms", e->at);
                mm_label(128, "2   Duration ms", e->length);
                mm_label(148, "3   Pitch / ID", e->note);
                mm_label(168, "4   Strength", e->velocity);
                mm_text(12, 202,
                        e->owner == REGENERATE ? "Regenerate"
                        : e->owner             ? "Keep reply"
                                               : "ARP   Audition",
                        MM_GOLD);
            } else
                mm_text(12, 94, "No events in this layer", MM_LILAC);
        }
    }
    if (mm_now < mm_hint_until) {
        static const char *msg[] = {"",
                                    "Saved",
                                    "Opened",
                                    "Stop before saving",
                                    "Repeat to confirm",
                                    "Empty or invalid",
                                    "Choose slot 1 - 8"};
        cv_rect(8, 207 - mm_row, 224, 26, RGB(35, 19, 58));
        if (mm_notice)
            mm_text(18, 212, msg[mm_notice], MM_GOLD);
        else if (mm_hint >= 0) {
            mm_text(18, 212, mm_param_names[mm_hint], MM_LILAC);
            const char *v = mm_value(mm_hint);
            if (v)
                mm_text(124, 212, v, MM_INK);
            else
                mm_num(146, 212, mm_p[mm_hint]);
        }
    }
}
void app_frame(void) {
    static uint32_t prev;
    app_input_only();
    if (mm_now - prev < 65)
        return;
    prev = mm_now;
    mm_scene = mm_p[AUTO_SCENE] ? (mm_p[SCENE] + mm_stage) % 6 : mm_p[SCENE];
    if (mm_scene != mm_last_scene) {
        mm_burst = 100;
        mm_last_scene = mm_scene;
    } else
        mm_burst = clamp(mm_burst - 16, 0, 100);
    int organLevel = mm_accent;
    for (int i = 0; i < 6; i++)
        if (mm_petals[i] > organLevel)
            organLevel = mm_petals[i];
    int inputs[] = {clamp(mm_v[0].level * 128, 0, 100), organLevel,
                    mm_playing ? 100 - (mm_grid_ticks % 15000) / 150 : mm_confidence * 20, mm_voice};
    if (mm_break == DISSOLVE || mm_ending) {
        for (int i = 0; i < 3; i++)
            inputs[i] *= mm_out;
    }
    for (int j = 0; j < 4; j++)
        mm_light[j] = inputs[j] * mm_p[MIX + mm_scene * 4 + j] / 100;
    mm_accent = clamp(mm_accent - 14, 0, 100);
    for (int i = 0; i < 6; i++)
        mm_petals[i] = clamp(mm_petals[i] - 10, 0, 100);
    for (int i = 4; i < MM_VOICES; i++)
        if (mm_v[i].target)
            mm_petals[mm_v[i].note % 6] = 100;
    for (int i = 0; i < 12; i++) {
        if (mm_hit[i] && mm_playing && (mm_light[0] || mm_light[1]))
            mm_map[i] = clamp(mm_map[i] + 1, 0, 32);
        if (!mm_playing && !mm_pad_active)
            mm_map[i] = 0;
        mm_hit[i] = clamp(mm_hit[i] - 12, 0, 100);
    }
    for (int i = 0; i < MM_VOICES; i++)
        if (mm_v[i].target)
            mm_hit[mm_v[i].note % 12] = 100;
    for (mm_row = 0; mm_row < 240; mm_row += 120) {
        cv_begin(240, 120, MM_BG);
        mm_screen();
        cv_blit(0, mm_row);
    }
}
void app_ui_init(void) {
    for (int y = 0; y < 240; y += 120) {
        cv_begin(240, 120, MM_BG);
        cv_blit(0, y);
    }
}
void app_say(const char *a, const char *b) {
    (void)a;
    (void)b;
}
