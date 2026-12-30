#pragma once
static uint32_t mm_keys, mm_buttons, mm_hint_until;
static int mm_hint = -1, mm_note_key[27], mm_pending, mm_focus, mm_notice, mm_confirm;
static const uint8_t mm_white[] = PLAT_WHITE_KEYS, mm_black[] = PLAT_BLACK_KEYS;
static int mm_find(int start, int dir, int phrase) {
    int prev = mm_event < mm_song.count ? mm_song.ev[mm_event].phrase : -1;
    for (int j = start; j >= 0 && j < mm_song.count; j += dir) {
        MmEvent *e = &mm_song.ev[j];
        if ((e->owner != 0) == mm_layer && (!phrase || e->phrase != prev))
            return j;
    }
    return -1;
}
static void mm_notice_show(int n) {
    mm_notice = n;
    mm_hint = -1;
    mm_hint_until = mm_now + 1400;
}
static void mm_edit(int id, int delta) {
    mm_param(id, mm_p[id] + delta, 1);
    mm_hint = id;
    mm_notice = 0;
    mm_hint_until = mm_now + 1200;
}
static void mm_example(int number) {
    mm_checkpoint();
    mm_defaults(&mm_song);
    mm_dirty = 1;
    mm_event = 0;
    if (!number)
        return;
    mm_p[GRID_ON] = 1;
    mm_p[PAD_A] = number == 1 ? 2 : 4;
    mm_p[ORG_A] = number == 1 ? 1 : 4;
    mm_song.grid[0][0] = (MmStep){48, 80, 0, 0};
    mm_song.grid[1][number] = (MmStep){0, 84, 65, 0};
    mm_song.grid[1][4] = (MmStep){67, 60, 45, -9};
    mm_song.ev[0] = (MmEvent){52000, 0, MARKER, 1, 0, 0, 0};
    mm_song.count = 1;
}
static void mm_library_action(int save) {
    if (mm_busy || mm_sounding()) {
        mm_notice_show(3);
        return;
    }
    if (save && mm_library >= 8) {
        mm_notice_show(6);
        return;
    }
    plat_file_t f = mm_file(mm_library);
    if ((save ? plat_file_size(&f) > 0 : mm_dirty) &&
        (!mm_confirm || mm_hint_until < mm_now || mm_confirm != (save ? 1 : 2))) {
        mm_confirm = save ? 1 : 2;
        mm_notice_show(4);
        return;
    }
    mm_confirm = 0;
    if (save) {
        mm_notice_show(mm_save(mm_library) ? 1 : 5);
        return;
    }
    if (mm_library >= 8)
        mm_example(mm_library - 8);
    else if (!mm_load(mm_library)) {
        mm_notice_show(5);
        return;
    }
    mm_event = 0;
    mm_page = STAGE;
    mm_armed = 0;
    mm_notice_show(2);
}
static void mm_play_key(int i) {
    static const int scale[] = {0, 2, 3, 5, 7, 8, 10};
    for (int j = 0; j < 16; j++)
        if (mm_white[j] == i) {
            if (mm_page == GRID) {
                mm_step = (mm_step / 16) * 16 + j;
                MmStep *t = &mm_song.grid[mm_lane][mm_step];
                if (!mm_record)
                    mm_checkpoint();
                t->velocity = t->velocity ? 0 : 90;
                mm_param(GRID_ON, 1, 1);
                mm_dirty = 1;
                return;
            }
            mm_manual_pad(36 + mm_p[KEY_ROOT] + scale[j % 7] + 12 * (j / 7), 98);
            return;
        }
    for (int j = 0; j < 11; j++)
        if (mm_black[j] == i) {
            static const int ext[] = {7, 12, 15, 19, 22, 26, 29, 31, 34, 38, 41};
            int note = mm_p[MODE] == 2 ? 60 + mm_p[KEY_ROOT] + scale[j % 7] + 12 * (j / 7)
                                       : mm_root + (mm_p[MODE] ? 12 : ext[j]);
            if (mm_ending || mm_break)
                return;
            mm_stress();
            mm_note_key[i] = note;
            if (mm_p[MODE] == 1) {
                int gate = 75 + 22 * j;
                mm_accent_note(note, gate, i + 128, 88);
                mm_accent_note(note + 3, gate, i + 128, 76);
                mm_accent_note(note + 7, gate, i + 128, 70);
            } else
                mm_accent_note(note, 0, i + 128, 105);
        }
}
static void mm_button(int b) {
    if (b == B_PLAY) {
        if (mm_playing || mm_sounding())
            mm_stop();
        else
            mm_begin(0, 0);
        return;
    }
    if (b == B_SEL) {
        mm_action(END);
        return;
    }
    if (b == B_HOME) {
        mm_page = STAGE;
        mm_hint_until = 0;
        return;
    }
    if (b == B_GLO) {
        mm_page = mm_page == LIBRARY ? STAGE : LIBRARY;
        mm_confirm = 0;
        return;
    }
    if (b == B_SAVE) {
        mm_library_action(1);
        return;
    }
    if (b == B_SEQ) {
        mm_page = mm_page == GRID ? STAGE : GRID;
        return;
    }
    if (b == B_REC) {
        mm_action(RECORD);
        return;
    }
    if (b == B_EDIT) {
        mm_page = mm_page == EVENTS ? PUNCH : mm_page == PUNCH ? MIXER : mm_page == MIXER ? STAGE : EVENTS;
        int j = mm_find(0, 1, 0);
        mm_event = j < 0 ? mm_song.count : j;
        return;
    }
    if (b == B_ARP) {
        if (mm_page == LIBRARY)
            mm_library_action(0);
        else if (mm_page == GRID)
            mm_edit(GRID_ON, mm_p[GRID_ON] ? -1 : 1);
        else if (mm_page == EVENTS && mm_event < mm_song.count && !mm_busy) {
            MmEvent e = mm_song.ev[mm_event];
            if (e.kind == ORGAN)
                mm_organ(e.note, e.velocity, e.length, -1, 0);
            else if (e.kind == PAD)
                mm_pad(e.note, e.velocity, 650, 0);
        } else if (mm_break)
            mm_resume();
        else if (!mm_armed)
            mm_action(ARM);
        else
            mm_action(ADVANCE);
        return;
    }
    if (b == B_OCTUP || b == B_OCTDN) {
        int d = b == B_OCTUP ? 1 : -1;
        if (mm_page == GRID)
            mm_step = (mm_step + d * 16 + 64) % 64;
        else if (mm_page == EVENTS || mm_page == PUNCH) {
            mm_layer = 1 - mm_layer;
            int j = mm_find(0, 1, 0);
            mm_event = j < 0 ? mm_song.count : j;
        } else
            mm_edit(MODE, (mm_p[MODE] + d + 3) % 3 - mm_p[MODE]);
        return;
    }
    if (b == B_FX && (mm_page == EVENTS || mm_page == GRID || mm_page == PUNCH) && !mm_busy) {
        mm_action(UNDO);
        return;
    }
    if (mm_page == EVENTS && !mm_busy) {
        if (b == B_ENV && mm_event < mm_song.count) {
            MmEvent e = mm_song.ev[mm_event];
            if (!e.owner)
                return;
            mm_checkpoint();
            for (int i = 0; i < mm_song.count; i++) {
                MmEvent *t = mm_song.ev + i;
                if (t->owner && t->phrase == e.phrase && t->kind == e.kind)
                    t->owner = e.owner == GENERATED ? REGENERATE : GENERATED;
            }
            mm_dirty = 1;
        }
        if (b == B_LFO && mm_song.count < MM_CAP) {
            mm_checkpoint();
            mm_event = mm_song.count++;
            mm_song.ev[mm_event] = (MmEvent){mm_from, 0, MARKER, 1, 0, 0, 0};
            mm_order(&mm_song);
            mm_dirty = 1;
        }
        return;
    }
    if (b == B_FX || b == B_ENV || b == B_LFO)
        mm_action((plat_buttons() & (1u << B_HOME)) ? PAUSE_PAD + mm_p[BREAK_TYPE]
                  : b == B_FX                       ? PAUSE_PAD
                  : b == B_ENV                      ? FADE
                                                    : ICE);
}
static void mm_turn(int k, int d) {
    if (mm_page == LIBRARY) {
        mm_library = clamp(mm_library + d, 0, 10);
        mm_confirm = 0;
        return;
    }
    if (mm_page == GRID) {
        if (k == EN_SELECT)
            mm_step = clamp(mm_step + d, 0, 63);
        else if (k == EN_ALGO)
            mm_lane = 1 - mm_lane;
        else if (k == EN_PRESET)
            mm_edit(PAD_LEN + mm_lane, d);
        else {
            MmStep *t = &mm_song.grid[mm_lane][mm_step];
            if (!mm_record)
                mm_checkpoint();
            if (k == EN_K1)
                t->note = clamp(t->note + d, 0, 127);
            if (k == EN_K2)
                t->velocity = clamp(t->velocity + d, 0, 127);
            if (k == EN_K3)
                t->length = clamp(t->length + d, 0, 127);
            if (k == EN_K4)
                t->shift = clamp(t->shift + d, -45, 45);
            mm_dirty = 1;
        }
        return;
    }
    if (mm_page == EVENTS) {
        if (k == EN_SELECT || k == EN_ALGO) {
            int dir = d > 0 ? 1 : -1;
            int j = mm_find(mm_event + dir, dir, k == EN_ALGO);
            if (j >= 0)
                mm_event = j;
            return;
        }
        if (mm_event >= mm_song.count || mm_busy)
            return;
        MmEvent *e = mm_song.ev + mm_event;
        mm_checkpoint();
        if (k == EN_K1 || k == EN_PRESET)
            e->at = clamp((int)e->at + d * (k == EN_K1 ? 10 : 1000), 0, 3600000);
        if (k == EN_K2)
            e->length = clamp(e->length + d * 10, 0, 65535);
        if (k == EN_K3 && e->kind != PARAM)
            e->note = clamp(e->note + d, 0, 127);
        if (k == EN_K4)
            e->velocity = e->kind == PARAM ? clamp(e->velocity + d, mm_min(e->note), mm_limit(e->note))
                                           : clamp(e->velocity + d, 0, 127);
        while (mm_event > 0 && e[-1].at > e->at) {
            MmEvent tmp = e[-1];
            e[-1] = *e;
            *e = tmp;
            e--;
            mm_event--;
        }
        while (mm_event + 1 < mm_song.count && e[1].at < e->at) {
            MmEvent tmp = e[1];
            e[1] = *e;
            *e = tmp;
            e++;
            mm_event++;
        }
        mm_dirty = 1;
        return;
    }
    if (mm_page == PUNCH) {
        if (k == EN_K1 || k == EN_SELECT)
            mm_from = clamp((int)mm_from + d * (k == EN_SELECT ? 1000 : 10), 0, 3599999);
        else
            mm_to = clamp((int)mm_to + d * (k == EN_K2 ? 10 : 1000), 1, 3600000);
        return;
    }
    if (mm_page == MIXER) {
        if (k < EN_K1)
            mm_edit(SCENE, d);
        else
            mm_edit(MIX + mm_p[SCENE] * 4 + k - EN_K1, d);
        return;
    }
    if (k == EN_SELECT) {
        mm_focus = (mm_focus + d + 240) % 24;
        mm_edit(mm_focus, 0);
    } else if (k == EN_ALGO)
        mm_edit(mm_focus, d);
    else if (k == EN_PRESET)
        mm_edit(SCENE, d);
    else {
        static const int ids[] = {PAD_BLEND, ORG_BLEND, REACTIVE, REPLY};
        mm_edit(ids[k - EN_K1], d);
    }
}
void app_input_only(void) {
    if (mm_order_pending) {
        mm_order(&mm_song);
        mm_order_pending = 0;
    }
    if (mm_pending) {
        int cmd = mm_pending;
        mm_pending = 0;
        if (cmd == 101) {
            // Read-only exchange window for an external simulator. Never writes to flash.
            const uint8_t *ptr = plat_data(0xd7000u);
            if (!mm_busy && ptr && mm_crc(ptr + 4, sizeof(mm_song)) == *(const uint32_t *)ptr) {
                memcpy(&mm_incoming, ptr + 4, sizeof(mm_song));
                if (mm_valid(&mm_incoming)) {
                    mm_checkpoint();
                    mm_song = mm_incoming;
                    mm_order(&mm_song);
                    mm_dirty = 1;
                    mm_event = 0;
                    mm_armed = 0;
                    mm_notice_show(2);
                } else
                    mm_notice_show(5);
            } else
                mm_notice_show(3);
        } else if (cmd == 100)
            mm_library_action(1);
        else if (cmd >= 80 && cmd < 88) {
            if (!mm_busy && mm_load(cmd - 80)) {
                mm_library = cmd - 80;
                mm_event = 0;
                mm_armed = 0;
                mm_notice_show(2);
            } else
                mm_notice_show(5);
        } else
            mm_action(cmd - 1);
    }
    uint32_t keys = plat_keys(), buttons = plat_buttons(), down = keys & ~mm_keys, up = mm_keys & ~keys;
    for (int i = 0; i < NB; i++)
        if (((buttons & ~mm_buttons) >> i) & 1)
            mm_button(i);
    for (int j = 0; j < NE; j++) {
        int d = plat_enc(j);
        if (d)
            mm_turn(j, d);
    }
    for (int i = 0; i < 27; i++) {
        if ((up >> i) & 1) {
            mm_release(i + 128);
            if (mm_note_key[i])
                mm_close_event(mm_note_key[i]);
            mm_note_key[i] = 0;
        }
        if ((down >> i) & 1)
            mm_play_key(i);
    }
    mm_keys = keys;
    mm_buttons = buttons;
    uint32_t lights = keys;
    if (mm_page == GRID)
        for (int j = 0; j < 16; j++)
            if (mm_song.grid[mm_lane][mm_step / 16 * 16 + j].velocity)
                lights |= 1u << mm_white[j];
    plat_leds((mm_playing << B_PLAY) | (mm_record << B_REC) | ((mm_page == GRID) << B_SEQ) |
                  (mm_dirty << B_SAVE) | (mm_armed << B_ARP),
              lights);
}
static void mm_midi(int status, int k, int v) {
    static int lane, index, note, length, shift, stress, dated;
    static uint32_t stamp, lastStamp;
    if ((status & 240) == 144 && v) {
        if ((status & 15) == 1)
            mm_accent_note(k, 0, k, v);
        else
            mm_manual_pad(k, v);
    }
    if ((status & 240) == 128 || ((status & 240) == 144 && !v)) {
        if ((status & 15) == 1) {
            mm_release(k);
            mm_close_event(k);
        }
    }
    if ((status & 240) != 176)
        return;
    if (k == 123) {
        mm_stop();
        return;
    }
    if (status != 189)
        return;
    if (k < 48)
        mm_param(k, v, 1);
    else
        switch (k) {
        case 50:
            lane = v & 1;
            break;
        case 51:
            index = v & 63;
            break;
        case 52:
            note = v;
            break;
        case 53:
            length = v;
            break;
        case 54:
            shift = clamp(v - 45, -45, 45);
            break;
        case 55:
            mm_song.grid[lane][index] = (MmStep){note, v, length, shift};
            mm_dirty = 1;
            break;
        case 60:
            if (v == STOP) {
                mm_pending = 0;
                mm_stop();
            } else if (v <= DISARM)
                mm_pending = v + 1;
            break;
        case 69:
            stamp = v;
            break;
        case 70:
            stamp |= v << 7;
            break;
        case 71:
            stamp |= v << 14;
            dated = 1;
            break;
        case 61:
            if (mm_session == mm_in_session &&
                (!dated || lastStamp == 0xffffffffu || ((stamp - lastStamp) & 0x1fffffu) < 0x100000u)) {
                if (dated)
                    lastStamp = stamp;
                mm_offline = 0;
                mm_external_at = mm_now;
                mm_cue(v, stress);
            }
            stress = dated = 0;
            break;
        case 62:
            stress = v;
            break;
        case 63:
            mm_offline = 0;
            mm_drop();
            break;
        case 64:
            mm_session = v;
            lastStamp = 0xffffffffu;
            mm_cancel();
            break;
        case 65:
            mm_in_session = v;
            break;
        case 68:
            mm_pending = 101;
            break;
        case 66:
            if (v < 8)
                mm_pending = 80 + v;
            break;
        case 67:
            if (v < 8) {
                mm_library = v;
                mm_pending = 100;
            }
            break;
        }
}
