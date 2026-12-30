// MirthMancer score v1. Keep the on-disk layout in sync with docs/Protocol.md.
#pragma once
#include <stdint.h>
enum {
    PAD_A,
    PAD_B,
    PAD_BLEND,
    ORG_A,
    ORG_B,
    ORG_BLEND,
    MODE,
    SCENE,
    AUTO_SCENE,
    REACTIVE,
    RHYTHM,
    COMPOSE,
    REPLY,
    TIMING,
    BREAK_TYPE,
    TEMPO,
    SWING,
    PAD_LEN,
    ORG_LEN,
    PAD_GAIN,
    ORG_GAIN,
    GRID_ON,
    VOICE_ON,
    KEY_ROOT,
    MIX = 24,
    PARAM_COUNT = 48
};
enum { PAD, ORGAN, PARAM, MARKER, RELEASE, VOCAL };
enum { LIVE, HOLD, DISSOLVE, FREEZE };
enum { STAGE, GRID, EVENTS, LIBRARY, MIXER, PUNCH };
enum { PLAY, STOP, END, PAUSE_PAD, FADE, ICE, RESUME, ARM, RECORD, UNDO, CLEAR, ADVANCE, DISARM };
enum { OWNED = 0, GENERATED = 1, REGENERATE = 2 };
#define MM_CAP 1200
#define MM_STEPS 64
#define MM_SLOTS 8
#define MM_FORMAT 0x31434d4du
typedef struct {
    uint8_t note, velocity, length;
    int8_t shift;
} MmStep;
typedef struct {
    uint32_t at;
    uint16_t length;
    uint8_t kind, note, velocity, owner;
    uint16_t phrase;
} MmEvent;
typedef struct {
    uint32_t magic, id, revision, duration;
    uint16_t count, reserved;
    uint8_t p[PARAM_COUNT];
    MmStep grid[2][MM_STEPS];
    MmEvent ev[MM_CAP];
} MmScore;
typedef char mm_fits[(sizeof(MmScore) == 14980) ? 1 : -1];
static MmScore mm_song, mm_undo PLAT_POOL, mm_incoming PLAT_POOL, mm_upload PLAT_POOL;

#include "controls.h"
static int mm_limit(int id) { return id >= MIX ? 100 : mm_limits[id]; }
static int mm_min(int id) { return id == PAD_LEN || id == ORG_LEN ? 1 : 0; }
static void mm_defaults(MmScore *s) {

    memset(s, 0, sizeof(*s));
    s->magic = MM_FORMAT;
    memcpy(s->p, mm_defaults_v1, 48);
    for (int k = 0; k < 2; k++)
        for (int i = 0; i < 64; i++)
            s->grid[k][i] = (MmStep){(uint8_t)(k ? 0 : 48), 0, 75, 0};
}
static int mm_valid(const MmScore *s) {
    if (s->magic != MM_FORMAT || s->count > MM_CAP || s->duration > 3600000)
        return 0;
    for (int i = 0; i < 48; i++)
        if (s->p[i] < mm_min(i) || s->p[i] > mm_limit(i))
            return 0;
    for (int i = 0; i < 128; i++) {
        const MmStep *t = &s->grid[i / 64][i % 64];
        if (t->note > 127 || t->velocity > 127 || t->length > 127 || t->shift > 45 || t->shift < -45)
            return 0;
    }
    for (int i = 0; i < s->count; i++) {
        const MmEvent *e = &s->ev[i];
        if ((i && e->at < s->ev[i - 1].at) || e->at > 3600000 || e->kind > VOCAL || e->owner > 2 ||
            e->velocity > 127 || e->note > 127)
            return 0;
        if (e->kind == PARAM &&
            (e->note >= 48 || e->velocity > mm_limit(e->note) || e->velocity < mm_min(e->note)))
            return 0;
    }
    return 1;
}
static void mm_order(MmScore *s) {
    for (unsigned i = 1; i < s->count; i++) {
        MmEvent e = s->ev[i];
        int j = i;
        while (j > 0 && s->ev[j - 1].at > e.at) {
            s->ev[j] = s->ev[j - 1];
            j--;
        }
        s->ev[j] = e;
    }
}
static int mm_dirty, mm_has_undo, mm_slot, mm_busy, mm_transfer;
static void mm_checkpoint(void) {
    memcpy(&mm_undo, &mm_song, sizeof(mm_song));
    mm_has_undo = 1;
}
static void mm_restore(void) {
    if (mm_has_undo) {
        memcpy(&mm_song, &mm_undo, sizeof(mm_song));
        mm_has_undo = 0;
        mm_dirty = 1;
    }
}
static plat_file_t mm_file(unsigned i) {
    // 8 independent 16 KiB pairs end before the panel calibration sectors.
    uint32_t a = 0x97000u + 0x8000u * i;
    return (plat_file_t){a, a + 0x4000u, 0x4000u};
}
static uint32_t mm_crc(const void *data, uint32_t n) {
    const uint8_t *p = data;
    uint32_t c = ~0u;
    while (n--) {
        c ^= *p++;
        for (int i = 0; i < 8; i++)
            c = (c >> 1) ^ ((0u - (c & 1u)) & 0xedb88320u);
    }
    return ~c;
}
static int mm_save(int i) {
    if (mm_busy || i < 0 || i >= MM_SLOTS || !mm_valid(&mm_song))
        return 0;
    plat_file_t f = mm_file(i);
    uint32_t n = sizeof(mm_song);
    mm_incoming = mm_song;
    if (!mm_incoming.id || i != mm_slot)
        mm_incoming.id = (plat_ms() * 2654435761u) ^ mm_crc(&mm_song, n) ^ (i + 1);
    if (!mm_incoming.id)
        mm_incoming.id = i + 1;
    mm_incoming.revision++;
    uint32_t crc = mm_crc(&mm_incoming, n);
    if (plat_file_begin(&f, n) || plat_file_write(&f, 0, (uint8_t *)&mm_incoming, n) ||
        plat_file_commit(&f, n, crc))
        return 0;
    mm_slot = i;
    mm_song.id = mm_incoming.id;
    mm_song.revision = mm_incoming.revision;
    mm_dirty = 0;
    return 1;
}
static int mm_load(int i) {
    if (mm_busy || i < 0 || i >= MM_SLOTS)
        return 0;
    plat_file_t f = mm_file(i);
    const uint8_t *data = plat_file_data(&f);
    if (!data || plat_file_size(&f) != (int)sizeof(mm_song))
        return 0;
    memcpy(&mm_incoming, data, sizeof(mm_song));
    if (mm_crc(&mm_incoming, sizeof(mm_song)) != *(const uint32_t *)(data - PLAT_FILE_HEAD + 12) ||
        !mm_valid(&mm_incoming))
        return 0;
    mm_song = mm_incoming;
    mm_order(&mm_song);
    mm_slot = i;
    mm_has_undo = mm_dirty = 0;
    return 1;
}
int app_file(uint32_t i, plat_file_info_t *f) {
    static const char *const names[] = {"01.mmc", "02.mmc", "03.mmc", "04.mmc",
                                        "05.mmc", "06.mmc", "07.mmc", "08.mmc"};
    if (i >= MM_SLOTS)
        return -1;
    plat_file_t file = mm_file(i);
    int n = plat_file_size(&file);
    *f = (plat_file_info_t){names[i], PLAT_FK_PROJECT, PLAT_FF_READ | PLAT_FF_WRITE,
                            n > 0 ? (uint32_t)n : 0, sizeof(mm_song)};
    return 0;
}
int app_file_busy(void) { return mm_busy || mm_dirty; }
int app_file_read(uint32_t i, uint32_t off, uint8_t *dst, uint32_t n) {
    plat_file_t f = mm_file(i);
    return i < MM_SLOTS ? plat_file_read(&f, off, dst, n) : -1;
}
int app_file_begin(uint32_t i, uint32_t n) {
    if (i >= MM_SLOTS || n != sizeof(mm_song) || app_file_busy())
        return -1;
    mm_transfer = i + 1;
    return 0;
}
int app_file_write(uint32_t i, uint32_t off, const uint8_t *src, uint32_t n) {
    if (i >= MM_SLOTS || mm_transfer != (int)i + 1 || off > sizeof(mm_song) || n > sizeof(mm_song) - off)
        return -1;
    memcpy((uint8_t *)&mm_upload + off, src, n);
    return 0;
}
int app_file_commit(uint32_t i, uint32_t n, uint32_t crc) {
    if (mm_transfer != (int)i + 1)
        return -1;
    mm_transfer = 0;
    if (i >= MM_SLOTS || app_file_busy() || n != sizeof(mm_song) || mm_crc(&mm_upload, n) != crc ||
        !mm_valid(&mm_upload))
        return -1;
    plat_file_t f = mm_file(i);
    return plat_file_begin(&f, n) || plat_file_write(&f, 0, (uint8_t *)&mm_upload, n) ||
                   plat_file_commit(&f, n, crc)
               ? -1
               : 0;
}
int app_file_delete(uint32_t i) {
    (void)i;
    return -1;
}
void app_file_changed(uint32_t i) { (void)i; }
