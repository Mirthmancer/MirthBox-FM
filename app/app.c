#include "fastmath.h"
static uint32_t mm_now;
#include "score.h"
static int mm_live_voice(void);
#include "audio.h"
#include "performance.h"
#include "panel.h"
#include "display.h"

void app_init(void) {
    mm_defaults(&mm_song);
    mm_tables();
    mm_to = 4000;
    mm_last_step[0] = mm_last_step[1] = -1;
}
void app_panic(void) {
    mm_stop();
    mm_drop();
}
void app_render(int32_t *lr, uint32_t n, uint32_t master) {
    static uint32_t frac;
    uint32_t pkt;
    int port;
    for (int i = 0; i < 64 && plat_midi_in(&pkt, &port); i++)
        mm_midi(pkt >> 8 & 255, pkt >> 16 & 127, pkt >> 24 & 127);
    frac += n * 1000;
    mm_clock(frac / 44100);
    frac %= 44100;
    mm_synth(lr, n, master);
}
#ifdef PLAT_HOST
int app_expect(const char *what, int *got) {
#define MM_TEST(name, v)                                                                                   \
    if (!strcmp(what, #name)) {                                                                            \
        *got = (v);                                                                                        \
        return 1;                                                                                          \
    }
    MM_TEST(pad, mm_pad_active)
    MM_TEST(root, mm_root) MM_TEST(scene, mm_scene) MM_TEST(mode, mm_p[MODE]) MM_TEST(organs, mm_count[1])
        MM_TEST(pads, mm_count[0]) MM_TEST(phase, mm_break) MM_TEST(playing, mm_playing)
            MM_TEST(armed, mm_armed) MM_TEST(connected, mm_connected) MM_TEST(voice, mm_voice)
                MM_TEST(pressure, mm_light[3]) MM_TEST(dirty, mm_dirty) MM_TEST(count, mm_song.count)
                    MM_TEST(rev, mm_song.revision) MM_TEST(page, mm_page) MM_TEST(slot, mm_slot)
                        MM_TEST(recording, mm_record) MM_TEST(step, mm_step) MM_TEST(lane, mm_lane)
                            MM_TEST(steps, mm_last_step[0]) MM_TEST(time, mm_position / 1000)
                                MM_TEST(phrase, mm_phrase) MM_TEST(notice, mm_notice)
                                    MM_TEST(first, mm_song.grid[0][0].velocity)
                                        MM_TEST(tempo, mm_p[TEMPO]) return 0;
}
#endif
