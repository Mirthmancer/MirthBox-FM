#pragma once
// Arrangement time is accumulated from samples. Vocal timing never advances it.
static uint32_t mm_local_until, mm_external_at;
static int mm_offline, mm_order_pending;
static int mm_record, mm_cursor, mm_base_count, mm_page, mm_lane, mm_step, mm_event, mm_layer, mm_library,
    mm_overflow;
static uint32_t mm_from, mm_to, mm_voice_at, mm_last_word, mm_last_stress, mm_next, mm_manual, mm_origin;
static int mm_phrase, mm_answer, mm_interval, mm_confidence, mm_punch, mm_last_step[2], mm_state,
    mm_session, mm_in_session;
static uint32_t mm_grid_ticks;
static int mm_live_voice(void) {
    return mm_armed && mm_connected && mm_speaking && !mm_break && !mm_ending;
}
static void mm_cancel(void) {
    mm_speaking = mm_answer = mm_confidence = 0;
    mm_next = 0;
}
static void mm_drop(void) {
    mm_cancel();
    for (int j = 0; j < MM_VOICES; j++)
        if (mm_v[j].source == 1)
            mm_v[j].target = 0;
    mm_connected = mm_armed = mm_voice = 0;
}
static void mm_close_event(int key) {
    if (!mm_record)
        return;
    for (int i = mm_song.count - 1; i >= mm_base_count; i--) {
        MmEvent *e = mm_song.ev + i;
        if (e->kind == ORGAN && e->note == key && !e->length) {
            e->length = clamp(mm_position - e->at, 1, 65535);
            break;
        }
    }
}
static void mm_log(int kind, int note, int vel, int length, int owner) {
    if (!mm_record || (mm_punch && (mm_layer != owner || mm_position < mm_from || mm_position >= mm_to)))
        return;
    if (mm_song.count >= MM_CAP) {
        mm_overflow = 1;
        return;
    }
    mm_song.ev[mm_song.count++] = (MmEvent){mm_position, length, kind, note, vel, owner, mm_phrase};
    mm_dirty = 1;
}
static void mm_finish(void) {
    if (mm_record) {
        for (int i = mm_base_count; i < mm_song.count; i++) {
            MmEvent *e = mm_song.ev + i;
            if (e->kind == ORGAN && !e->length)
                e->length = clamp(mm_position - e->at, 1, 65535);
        }
        if (mm_position > mm_song.duration)
            mm_song.duration = mm_position;
        mm_record = 0;
        mm_order_pending = 1;
    }
    mm_punch = 0;
}
static void mm_stop(void) {
    mm_finish();
    mm_reset_audio();
    mm_playing = mm_break = mm_ending = mm_busy = 0;
    mm_cancel();
    mm_state = 1;
    mm_offline = 0;
    mm_base_count = mm_cursor = mm_position = mm_grid_ticks = mm_origin = mm_phrase = mm_manual = mm_stage =
        0;
    mm_last_step[0] = mm_last_step[1] = -1;
    mm_tap_count = 0;
}
static void mm_seek(uint32_t at) {
    mm_position = mm_origin = at;
    mm_grid_ticks = 0;
    mm_last_step[0] = mm_last_step[1] = -1;
    mm_cursor = 0;
    while (mm_cursor < mm_base_count && mm_song.ev[mm_cursor].at < at)
        mm_cursor++;
    mm_cancel();
}
static void mm_begin(int record, int punch) {
    mm_stop();
    if (mm_order_pending) {
        mm_order(&mm_song);
        mm_order_pending = 0;
    }
    mm_playing = 1;
    mm_state = 0;
    mm_record = record;
    mm_punch = punch;
    mm_overflow = 0;
    if (record)
        mm_checkpoint();
    if (punch) {
        int j = 0;
        for (int i = 0; i < mm_song.count; i++) {
            MmEvent e = mm_song.ev[i];
            if (e.at >= mm_from && e.at < mm_to && ((e.owner != 0) == mm_layer) && e.kind != MARKER)
                continue;
            mm_song.ev[j++] = e;
        }
        mm_song.count = j;
        mm_dirty = 1;
    }
    mm_base_count = mm_song.count;
    mm_seek(punch ? mm_from : 0);
    if (punch)
        for (int i = 0; i < mm_cursor; i++) {
            MmEvent e = mm_song.ev[i];
            if (e.owner == REGENERATE)
                continue;
            if (e.kind == PAD && (!e.length || e.at + e.length > mm_from))
                mm_pad(e.note, e.velocity, e.length ? e.at + e.length - mm_from : 0, 2);
            if (e.kind == RELEASE)
                for (int j = 0; j < 4; j++)
                    mm_v[j].target = 0;
            if (e.kind == ORGAN && e.at + e.length > mm_from)
                mm_organ(e.note, e.velocity, e.at + e.length - mm_from, -1, 2);
        }
}
static void mm_param(int id, int v, int capture) {
    if (id < 0 || id >= 48)
        return;
    v = clamp(v, mm_min(id), mm_limit(id));
    if (mm_p[id] == v)
        return;
    mm_p[id] = v;
    if (capture) {
        mm_dirty = 1;
        mm_log(PARAM, id, v, 0, 0);
    }
    if (id == VOICE_ON && capture) {
        mm_armed = v;
        mm_cancel();
    }
}
static int mm_gaps[3], mm_gap_index;
static void mm_stress(void) {
    int d = mm_now - mm_tap_at;
    if (d < 110)
        return;
    mm_tap_at = mm_now;
    if (d > 1400) {
        mm_tap_count = 0;
        return;
    }
    mm_gaps[mm_gap_index++ % 3] = d;
    mm_tap_count = clamp(mm_tap_count + 1, 0, 3);
    mm_tap_interval = mm_tap_count == 1 ? d : (mm_tap_interval * 2 + d) / 3;
}
static void mm_manual_pad(int note, int vel) {
    if (mm_ending || mm_break)
        return;
    mm_state = 0;
    mm_manual = mm_now + 2600;
    mm_cancel();
    mm_pad(note, vel, 0, 0);
    mm_log(PAD, mm_root, vel, 0, 0);
}
static void mm_accent_note(int note, int length, int key, int vel) {
    if (mm_ending || mm_break)
        return;
    mm_state = 0;
    mm_manual = mm_now + 800;
    mm_cancel();
    mm_organ(note, vel, length, key, 0);
    mm_log(ORGAN, note, vel, length, 0);
}
static int mm_kept(int kind) {
    for (int i = 0; i < mm_base_count; i++) {
        MmEvent *e = mm_song.ev + i;
        if (e->owner == GENERATED && e->phrase == mm_phrase && e->kind == kind)
            return 1;
    }
    return 0;
}
static void mm_generate(int kind, int note, int vel, int length) {
    if (mm_kept(kind))
        return;
    if (kind == PAD)
        mm_pad(note, vel, length, 1);
    else
        mm_organ(note, vel, length, -1, 1);
    mm_log(kind, note, vel, length, GENERATED);
}
static void mm_cue(int intensity, int stress) {
    if (!mm_offline && mm_session != mm_in_session)
        return;
    mm_voice_at = mm_now;
    mm_connected = 1;
    mm_voice = clamp(intensity, 0, 100);
    if (!mm_armed || mm_state || mm_break || mm_ending || mm_now < mm_manual)
        return;
    if (intensity > 9) {
        if (!mm_speaking) {
            mm_phrase++;
            mm_answer = 0;
            mm_speaking = 1;
            for (int j = 4; j < MM_VOICES; j++)
                if (mm_v[j].source == 1)
                    mm_v[j].target = 0;
            if (mm_p[COMPOSE] && (!mm_pad_active || mm_phrase % (1 + (100 - mm_p[COMPOSE]) / 20) == 0)) {
                static const int bases[] = {0, 5, 3, 7, 10, 5};
                mm_generate(PAD, 43 + mm_p[KEY_ROOT] + bases[(mm_phrase - 1 + mm_stage) % 6],
                            56 + mm_p[COMPOSE] / 3, 0);
            }
        }
        mm_last_word = mm_now;
        if (stress > 0 && mm_now - mm_last_stress > 140) {
            mm_stress();
            int d = mm_now - mm_last_stress;
            mm_last_stress = mm_now;
            if (d >= 210 && d < 1250) {
                int error = d - mm_interval;
                if (error < 0)
                    error = -error;
                if (!mm_confidence || error < mm_interval / 3) {
                    mm_interval = mm_confidence ? (mm_interval * 3 + d) / 4 : d;
                    mm_confidence = clamp(mm_confidence + 1, 0, 5);
                } else
                    mm_confidence--;
            } else
                mm_confidence = 0;
            if (mm_confidence >= 2 && mm_p[RHYTHM])
                mm_generate(ORGAN, mm_root + 12 + (mm_phrase % 2) * 7, 20 + mm_p[RHYTHM] / 2,
                            mm_interval / 4);
        }
    }
}
static int mm_manual_answer;
static void mm_request_reply(void) {
    if (mm_break || mm_ending || mm_state || !mm_p[REPLY])
        return;
    mm_manual_answer = 1;
    mm_phrase++;
    mm_answer = 1 + mm_p[REPLY] / 34;
    mm_next = mm_now + 120;
}
static void mm_follow(void) {
    if (mm_offline) {
        if (mm_now < mm_local_until || mm_break)
            mm_voice_at = mm_now;
        else
            mm_offline = 0;
    }
    if (mm_connected && mm_now - mm_voice_at > 320) {
        mm_drop();
        return;
    }
    if (!mm_answer)
        mm_manual_answer = 0;
    if (mm_state || (!mm_manual_answer && (!mm_armed || !mm_connected)) || mm_break || mm_ending)
        return;
    if (mm_now - mm_last_stress > 1500)
        mm_confidence = 0;
    if (mm_speaking && mm_now - mm_last_word > 400) {
        mm_speaking = 0;
        if (mm_p[REPLY]) {
            mm_answer = 1 + mm_p[REPLY] / 34;
            mm_next = mm_now + 120;
        }
        if (mm_p[COMPOSE] && mm_phrase % 4 == 0)
            mm_stage = clamp(mm_stage + 1, 0, 4);
    }
    if (mm_answer && mm_now >= mm_next) {
        static const int reply[] = {0, 12, 15, 19};
        mm_generate(ORGAN, mm_root + reply[mm_answer], 26 + mm_p[REPLY] / 2, 160);
        mm_next = mm_now + (mm_tap_count >= 3 ? mm_gaps[(mm_gap_index + 3 - mm_answer) % 3]
                            : mm_confidence   ? mm_interval / 2
                                              : 260);
        mm_answer--;
    }
}
static MmEvent mm_resume_pad;
static int mm_held;
static void mm_resume(void) {
    if (!mm_break)
        return;
    if (mm_p[TIMING] == 2 && mm_playing) {
        uint32_t target = 0;
        for (int i = 0; i < mm_base_count; i++)
            if (mm_song.ev[i].kind == MARKER && mm_song.ev[i].at > mm_position) {
                target = mm_song.ev[i].at;
                break;
            }
        if (!target) {
            mm_break = 0;
            mm_cancel();
            return;
        }
        mm_seek(target);
    }
    if (mm_p[TIMING] == 1 && mm_held) {
        MmEvent e = mm_resume_pad;
        if (mm_held < 0 || (e.length && e.at + e.length <= mm_position)) {
            for (int j = 0; j < 4; j++)
                mm_v[j].target = 0;
        } else
            mm_pad(e.note, e.velocity, e.length ? e.at + e.length - mm_position : 0, 2);
    }
    mm_cancel();
    mm_break = 0;
}
static void mm_action(int cmd) {
    switch (cmd) {
    case PLAY:
        mm_begin(0, 0);
        break;
    case STOP:
        mm_stop();
        break;
    case END:
        if (!mm_ending) {
            mm_finish();
            mm_cancel();
            mm_playing = 0;
            mm_ending = mm_now + 1600;
            mm_state = 1;
        }
        break;
    case PAUSE_PAD:
    case FADE:
    case ICE:
        if (mm_ending)
            break;
        if (mm_break == cmd - 2) {
            mm_resume();
            break;
        }
        if (!mm_break)
            mm_held = 0;
        mm_cancel();
        mm_break = cmd - 2;
        mm_read = mm_write;
        for (int i = 4; i < MM_VOICES; i++)
            mm_v[i].target = 0;
        break;
    case RESUME:
        mm_resume();
        break;
    case DISARM:
        mm_armed = 0;
        mm_cancel();
        for (int i = 0; i < MM_VOICES; i++)
            if (mm_v[i].source == 1)
                mm_v[i].target = 0;
        break;
    case ARM:
        mm_armed = 1;
        mm_cancel();
        break;
    case RECORD:
        if (mm_record)
            mm_stop();
        else
            mm_begin(1, mm_page == PUNCH && mm_to > mm_from);
        break;
    case UNDO:
        if (!mm_busy) {
            mm_restore();
            mm_event = 0;
        }
        break;
    case CLEAR:
        if (!mm_busy) {
            mm_checkpoint();
            mm_defaults(&mm_song);
            mm_dirty = 1;
            mm_event = 0;
        }
        break;
    case ADVANCE:
        if (mm_break)
            mm_resume();
        else {
            mm_stage = (mm_stage + 1) % 5;
            mm_cancel();
            mm_request_reply();
            mm_log(MARKER, mm_stage, 0, 0, 0);
        }
        break;
    }
}
static void mm_grid(int lane, int skip) {
    int len = mm_p[PAD_LEN + lane], s = mm_grid_ticks / 15000;
    // Offset the target boundary, never the clock. A negative shift can start next step early.
    for (int j = s - 1; j <= s + 1; j++) {
        if (j <= mm_last_step[lane])
            continue;
        MmStep *t = &mm_song.grid[lane][j % len];
        int due = j * 15000 + 150 * (t->shift + ((j & 1) ? mm_p[SWING] : 0));
        if ((int)mm_grid_ticks < due)
            continue;
        mm_last_step[lane] = j;
        if (!t->velocity || !mm_p[GRID_ON])
            continue;
        if (skip) {
            if (!lane) {
                mm_resume_pad = (MmEvent){mm_position, 0, PAD, t->note, t->velocity, 0, 0};
                mm_held = 1;
            }
            continue;
        }
        int length = t->length ? clamp(t->length * 150 / (mm_p[TEMPO] + 40), 1, 65535) : 0;
        if (lane)
            mm_organ(t->note ? t->note : mm_root + 12, t->velocity, length ? length : 120, -1, 3);
        else
            mm_pad(t->note, t->velocity, length, 3);
    }
}
static void mm_clock(uint32_t dt) {
    mm_now += dt;
    mm_anim = (mm_anim + dt) % 3600000;
    if (mm_ending && (int32_t)(mm_now - mm_ending) >= 0)
        mm_stop();
    mm_follow();
    if (mm_playing && (!mm_break || mm_p[TIMING] == 1)) {
        mm_position += dt;
        mm_grid_ticks += dt * (mm_p[TEMPO] + 40);
        for (int n = 0; n < 32 && mm_cursor < mm_base_count && mm_song.ev[mm_cursor].at <= mm_position;
             n++) {
            MmEvent e = mm_song.ev[mm_cursor++];
            if (e.owner == REGENERATE)
                continue;
            if (mm_break) {
                if (e.kind == PAD) {
                    mm_resume_pad = e;
                    mm_held = 1;
                }
                if (e.kind == RELEASE)
                    mm_held = -1;
                continue;
            }
            switch (e.kind) {
            case PAD:
                mm_pad(e.note, e.velocity, e.length, 2);
                break;
            case ORGAN:
                mm_organ(e.note, e.velocity, e.length ? e.length : 140, -1, 2);
                break;
            case PARAM:
                mm_param(e.note, e.velocity, 0);
                break;
            case MARKER:
                mm_stage = e.note % 5;
                mm_request_reply();
                break;
            case VOCAL:
                if (!mm_external_at || mm_now - mm_external_at > 330) {
                    mm_offline = 1;
                    mm_local_until = mm_now + 900;
                    if (e.phrase && e.velocity > 9 && !mm_speaking)
                        mm_phrase = e.phrase - 1;
                    mm_cue(e.velocity, e.note);
                }
                break;
            case RELEASE:
                for (int j = 0; j < 4; j++)
                    mm_v[j].target = 0;
                break;
            }
        }
        mm_grid(0, mm_break);
        mm_grid(1, mm_break);
        if ((mm_punch && mm_position >= mm_to) || mm_position >= 3600000)
            mm_stop();
    }

    mm_busy = mm_playing || mm_sounding() || mm_order_pending;
}
