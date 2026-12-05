// euclid: a sequencer of level 5 (docs/level-5.md) for the synth and the drum: four Euclidean rhythm lanes for each,
// kept with the tape through level 7 (docs/level-7.md). DESIGN.md is the law; the section numbers below are its.
// Names no address of the firmware and changes no place of it. The logic is in core/ (eu_rule.h the rule and the
// patterns, eu_player.h the records and the tick, eu_keep.h the kept form and the texts); this file holds it to the
// base's threads (section 4). Compiled for the PC as it is, with OP1F_HOST (host/sim.cpp). Nothing here has run on a unit.
//
// The threads (section 4, the table of shared words in section 2).
//   tick      the sequencer thread: the clock and every note call (eu_tick decides, eu_perform calls). It alone
//             touches the tick state RUN; it reads the records through their sequence words
//   key       any thread, the audio thread among them: writes `assign` inside op1f_mask while a T key is held, and
//             answers 0, so the key plays; (version 4) but first, with record down on a standing tape and the host
//             stopped, bumps arm[host] inside op1f_mask and takes the key (the armed start)
//   run       the key, a MIDI or the start thread: on STOP only (version 3), inside op1f_mask, bumps epoch[host] and
//             clears `ticking`, which the tick sets inside op1f_mask only while the epoch it read first has not moved
//   input     the key thread (turns, T keys, knob presses); keys 13 to 53 are answered 0 before anything is read,
//             but (version 4) record (33), which may come on any thread: one store of rec_key, first of all
//   shown, changed, playing   the display thread, outside the frame: single words
//   frame     the display thread: everything else (the lanes, the masks, the records, the keep, the page, the log)
// No callback but the frame logs; only the tick calls op1f_note_on / op1f_note_off, never inside a masked section.
//
// Nothing is divided, nothing of a runtime is called, no float, no 64-bit number, no heap, no constructor at start,
// no struct copy by the compiler.

#include "build_r6e_card.h"
#include "euclid_core.h"                                              // the core's four headers (section 10)

typedef unsigned int u32;

extern "C" const Op1fCard op1f_card_euclid OP1F_NAMED("op1f_card_euclid");
#define CARD (&op1f_card_euclid)

// The core mirrors some of the header's numbers so that it includes nothing: held to the header here.
static_assert((int)EU_ANS_NO_FILE == (int)OP1F_NO_FILE && (int)EU_ANS_TOO_LARGE == (int)OP1F_TOO_LARGE &&
              (int)EU_ANS_NOT_NOW == (int)OP1F_NOT_NOW, "the keep's answers are the header's");
static_assert((int)EU_TOLD_LOADED == (int)OP1F_KEPT_LOADED && (int)EU_TOLD_MADE == (int)OP1F_KEPT_MADE, "the keep's hows are the header's");
static_assert((int)EU_CLOCK_TAPE == (int)OP1F_CLOCK_TAPE, "the player's tape clock is the header's");
static_assert((int)EU_CLOCK_OWN == (int)OP1F_CLOCK_OWN, "the player's own clock is the header's (version 4)");
static_assert((int)EU_FLAG_GATE == 3 && (int)EU_FLAG_MUTED == 4 && (int)EU_LANE_GATE == (int)EU_FLAG_GATE &&
              (int)EU_LANE_MUTED == (int)EU_FLAG_MUTED, "the lane's flags as section 2, the keep's as the player's");

// The host sim's hook at the two points of `key` where another writer of `assign` may come in (outside the masked
// section). Nothing on the unit.
#ifndef EU_KEY_BETWEEN
#define EU_KEY_BETWEEN() ((void)0)
#endif
// And at three points of the tick where `run` may come in (after its read of the epoch). Nothing on the unit.
#ifndef EU_TICK_BETWEEN
#define EU_TICK_BETWEEN(at) ((void)0)
#endif

enum { FRAME_LEVEL_4 = 40, INPUT_LEVEL_4 = 40, TICK_LEVEL_5 = 32, KEY_LEVEL_5 = 32, ASK = 0 };
enum { KNOBS = 4, TURNED = 8,                                         // turned[k], +4 with shift
       KEY_T1 = 6, KEY_T4 = 9, KEY_PLAYS_LO = 13, KEY_PLAYS_HI = 53, KEY_RECORD = 33,
       CLICK_BLUE = 54, CLICK_SECOND = 55, CLICK_GREY = 56, CLICK_RED = 57,
       PRESS_BLUE = 61, PRESS_RED = 64 };
enum { PAD_LO = 53, PAD_HI = 76, VEL_LO = 7, VEL_HI = 127, ACCENT_HI = 7,
       QUIET_FRAMES = 30, FLASH_MS = 2000, PERIOD_FRAMES = 600, COUNT_LINES = 30, RUN_LINES = 30, TURN_MOST = 127, PRESS_MOST = 16 };
// (version 4) rec_key's bits (section 2): record (33) down; the tape standing at that down (R7); `mine` at that down;
// the downs seen from bit 16
enum { REC_DOWN = 1, REC_STANDING = 2, REC_MINE = 4, REC_DOWNS_AT = 16 };

static const char LOG_FILE[] = "op1f/euclid.cpp";
static const char KEPT[] = "euclid_lanes";

// ---- the shared single words (section 2's table). Each has one writer, or is written inside op1f_mask.
static struct {
    volatile u32 turned[TURNED];                     // input
    volatile u32 pick;                               // input: serial << 4 | lane
    volatile u32 mute;                               // input: bit i flipped by each shift + T(i+1)
    volatile u32 t_held;                             // input (lane + 1, 0 none); the frame clears it when the page is gone
    volatile u32 t_down;                             // input alone: bit i while T(i+1) is down (taken by a plain DOWN)
    volatile u32 press_next, press_prev, press_rot0, realign_req;   // input: counters
    volatile u32 assign;                             // key, inside op1f_mask: serial << 16 | host << 15 | lane << 8 | note
    volatile u32 epoch[2];                           // run (STOP only, version 3), inside op1f_mask
    volatile u32 pos_word[2], clock_word;            // tick: 4 x 5-bit pos; tempo | clock << 16
    volatile u32 ticking;                            // tick (host + 1), inside op1f_mask; run (STOP) clears its own host's
    volatile u32 shown_where, shown_how, told;       // shown; changed
    // the tick's counts (the tick alone writes them) and run's (inside op1f_mask)
    volatile u32 ticks, ons, offs, refused, late, gaps, rec_refused, realigns, stops;
    // (version 4) stop and start (section 2's table; the tick alone owns the stop state, the others ask by counter)
    volatile u32 toggle[2];                          // input: clicks of the second knob for host h (counter)
    volatile u32 arm[2];                             // key, inside op1f_mask: armed starts asked for host h (counter)
    volatile u32 rec_key;                            // input at 33's DOWN and UP, one store each; the frame's heal clears
                                                     // bit 0 inside op1f_mask: REC_* bits, the downs seen from bit 16
    volatile u32 run_word;                           // tick: bits 0-1 host stopped; bits 8-15, 16-23 the clicks taken
    volatile u32 clicks, armed, back, turns;         // tick: its counts (turns: the clock it is handed turned to TAPE)
} sh;

static EuRecords REC;                                // the published records: the frame writes, the tick reads
static EuRun RUN;                                    // the tick's alone

// ---- tick (section 4, a tick in order)
struct EuCalls {                                     // eu_perform's note calls and its single-word read of the epoch
    u32 h;
    int on(unsigned note, unsigned vel) { return op1f_note_on(CARD, note, vel, 0); }
    int off(unsigned note) { return op1f_note_off(CARD, note, 0); }
    unsigned epoch() { return sh.epoch[h]; }
};

extern "C" void euclid_tick(const Op1fTick* now) OP1F_NAMED("euclid_tick");
extern "C" void euclid_tick(const Op1fTick* now) {
    if (now->bytes < (u32)TICK_LEVEL_5 || now->host > 1u) return;
    u32 h = now->host;
    EuTickIn in;
    in.epoch = sh.epoch[h];                          // first: a STOP after this moves it, and `ticking` stays clear
    EU_TICK_BETWEEN(0);
    in.host = h; in.pulse = now->pulse; in.count = now->count; in.clock = now->clock; in.jumped = now->jumped;
    in.us = now->us; in.ms = op1f_ms(); in.realign_req = sh.realign_req;
    in.toggle = sh.toggle[h]; in.arm = sh.arm[h];    // (version 4) after the epoch: one read each, taken by difference
    EuActions a;
    eu_tick(&RUN, &REC, &in, &a);                    // steps 1, 2 and 6: decides, calls nothing
    EU_TICK_BETWEEN(1);
    EuCalls c;
    c.h = h;
    EuDone d;
    eu_perform(&RUN, &a, c, &d);                     // steps 3 to 5: offs, then each on with the epoch re-read
    EU_TICK_BETWEEN(2);
    u32 was = op1f_mask();                           // `ticking` only if no STOP came since the epoch was read
    if (sh.epoch[h] == in.epoch) sh.ticking = h + 1u;
    op1f_unmask(was);
    sh.pos_word[0] = a.pos_word[0];
    sh.pos_word[1] = a.pos_word[1];
    sh.run_word = a.run_word;                        // (version 4) the stop state as the tick left it, one store
    // (version 4) the turns to TAPE, from the clock the last tick published (R12), before clock_word is written
    if (now->clock == (u32)OP1F_CLOCK_TAPE && (sh.clock_word >> 16) != (u32)OP1F_CLOCK_TAPE) sh.turns = sh.turns + 1u;
    sh.clock_word = (now->tempo > 0xFFFFu ? 0xFFFFu : now->tempo) | (now->clock & 0xFFFFu) << 16;
    sh.ticks = sh.ticks + 1u;
    sh.ons = sh.ons + d.ons;
    sh.offs = sh.offs + d.offs + (d.late_end - d.late_end_refused);
    sh.refused = sh.refused + d.on_refused + d.off_refused;
    sh.late = sh.late + a.late;
    sh.gaps = sh.gaps + a.gap;
    sh.rec_refused = sh.rec_refused + a.rec_refused;
    sh.realigns = sh.realigns + a.realigned;
    sh.clicks = sh.clicks + a.clicks;                // (version 4)
    sh.armed = sh.armed + a.armed;
    sh.back = sh.back + a.back;
}

// ---- key (section 1 "Assigning", section 4): takes no key but the armed start's (version 4)
extern "C" int euclid_key(const Op1fKey* e) OP1F_NAMED("euclid_key");
extern "C" int euclid_key(const Op1fKey* e) {
    if (e->bytes < (u32)KEY_LEVEL_5 || e->host > 1u || e->what != (u32)OP1F_DOWN || e->note > 127u) return 0;
    // (version 4, R17) The assignment is decided first, exactly version 3's condition (the page up for the key's host
    // and a T key held): a record word left set by a lost UP can never block or replace the T + key gesture.
    u32 held = sh.t_held;
    if (held >= 1u && held <= 4u && (sh.shown_how & (u32)OP1F_SHOWN_UP) && sh.shown_where == e->host) {
        u32 word = e->host << 15 | (held - 1u) << 8 | e->note;
        EU_KEY_BETWEEN();
        u32 was = op1f_mask();
        sh.assign = (((sh.assign >> 16) + 1u) << 16) | word;   // the serial taken and bumped in one masked section
        op1f_unmask(was);
        EU_KEY_BETWEEN();
        return 0;
    }
    // (version 4) The armed start (D4, R7), keys and MIDI alike, when the key does not assign: record down with the
    // tape standing at its DOWN, and this host stopped (as the tick last published). Asks the tick to start the lanes
    // and takes the key, so it does not sound; its UP is answered 0 by the line above. Never writes `assign` (D5: the
    // key changes no lane value).
    if ((sh.rec_key & (u32)(REC_DOWN | REC_STANDING)) == (u32)(REC_DOWN | REC_STANDING) && (sh.run_word >> e->host) & 1u) {
        u32 was = op1f_mask();
        sh.arm[e->host] = sh.arm[e->host] + 1u;      // several threads may interleave: none lost
        op1f_unmask(was);
        return 1;
    }
    return 0;
}

// ---- run: no note call; the base ends what sounds once a STOP has come back
// Version 3: only a STOP moves the epoch. An ON changes nothing. It is late only when ticks came back without one
// (after a STOP for an instrument change): the base sends it at an entry of the sequencer's screen (build_r6_seq.cpp
// ctl_on) while notes sound; a moved epoch forgot notes the base had not ended. Each off or change is a STOP first.
extern "C" void euclid_run(unsigned host, unsigned how) OP1F_NAMED("euclid_run");
extern "C" void euclid_run(unsigned host, unsigned how) {
    if (host > 1u || how != (unsigned)OP1F_RUN_STOP) return;
    u32 was = op1f_mask();
    sh.epoch[host] = sh.epoch[host] + 1u;
    if (sh.ticking == host + 1u) sh.ticking = 0;
    sh.stops = sh.stops + 1u;
    op1f_unmask(was);
}

extern "C" void euclid_shown(unsigned where, unsigned how) OP1F_NAMED("euclid_shown");
extern "C" void euclid_shown(unsigned where, unsigned how) {
    sh.shown_where = where;
    sh.shown_how = how;
}

extern "C" int euclid_playing(unsigned host) OP1F_NAMED("euclid_playing");
extern "C" int euclid_playing(unsigned host) {
    if (host > 1u || (sh.run_word >> host) & 1u) return 0;            // (version 4) 0 while the host is stopped (D2)
    return sh.ticking == host + 1u ? 1 : 0;
}

extern "C" void euclid_changed(unsigned where, unsigned which, unsigned how) OP1F_NAMED("euclid_changed");
extern "C" void euclid_changed(unsigned where, unsigned which, unsigned how) {
    if (where != (unsigned)OP1F_KEEP_TAPE || which != 0 || how > 31u) return;
    sh.told = sh.told | (1u << how);
}

// ---- input (section 7). Answers 1 for every event it takes.
static u32 bumped(u32 word, u32 lane) { return (((word >> 4) + 1u) << 4) | lane; }

extern "C" int euclid_input(const Op1fInput* e) OP1F_NAMED("euclid_input");
extern "C" int euclid_input(const Op1fInput* e) {
    if (e->bytes < (u32)INPUT_LEVEL_4) return 0;
    u32 what = e->what, k = e->key;
    // (version 4) Record (33), on any thread, mine or not, before anything else: one store of rec_key each. Its DOWN
    // reads the clock the tick last published (R7) and answers OP1F_SEEN, so the key goes on and its UP comes here too.
    // With `shift` set it arms nothing and is answered 0 below, as DOWN_SHIFT (R19).
    if (k == (u32)KEY_RECORD && what == (u32)OP1F_DOWN && !e->shift) {
        u32 c = sh.clock_word >> 16, r = sh.rec_key;
        sh.rec_key = (((r >> REC_DOWNS_AT) + 1u) << REC_DOWNS_AT) | (e->mine ? (u32)REC_MINE : 0u) |
                     (c != (u32)OP1F_CLOCK_TAPE ? (u32)REC_STANDING : 0u) | (u32)REC_DOWN;
        return OP1F_SEEN;
    }
    if (k == (u32)KEY_RECORD && what == (u32)OP1F_UP) { sh.rec_key = sh.rec_key & ~(u32)REC_DOWN; return 0; }
    if (what != (u32)OP1F_TURN && k >= (u32)KEY_PLAYS_LO && k <= (u32)KEY_PLAYS_HI) return 0;   // maybe the audio thread
    if (what == (u32)OP1F_UP && k >= (u32)KEY_T1 && k <= (u32)KEY_T4) {   // an up goes where its down went, mine or not
        u32 down = sh.t_down & ~(1u << (k - (u32)KEY_T1));
        sh.t_down = down;
        if (sh.t_held == k - (u32)KEY_T1 + 1u) {                      // another T key still down holds on
            u32 held = down & 1u ? 1u : down & 2u ? 2u : down & 4u ? 3u : down & 8u ? 4u : 0u;
            sh.t_held = held;
            if (held) sh.pick = bumped(sh.pick, held - 1u);           // and chosen: the page shows where a key goes
        }
    }
    if (!e->mine) return 0;
    if (what == (u32)OP1F_TURN) {
        if (k >= (u32)KNOBS) return 0;
        u32 i = k + (e->shift ? (u32)KNOBS : 0u);
        sh.turned[i] = sh.turned[i] + (u32)(e->turn >> 10);           // 1024 a step; more than 0 up
        return 1;
    }
    if (what != (u32)OP1F_DOWN && what != (u32)OP1F_DOWN_SHIFT && what != (u32)OP1F_UP) return 0;
    u32 tkey = k >= (u32)KEY_T1 && k <= (u32)KEY_T4;
    u32 ours = tkey || (k >= (u32)CLICK_BLUE && k <= (u32)CLICK_RED) || (k >= (u32)PRESS_BLUE && k <= (u32)PRESS_RED);
    if (!ours) return 0;
    if (what == (u32)OP1F_UP) return 1;
    u32 shifted = what == (u32)OP1F_DOWN_SHIFT || e->shift != 0u;
    if (tkey) {
        u32 lane = k - (u32)KEY_T1;
        if (shifted) sh.mute = sh.mute ^ (1u << lane);             // a toggle bit a lane: none lost in a frame
        else { sh.pick = bumped(sh.pick, lane); sh.t_down = sh.t_down | (1u << lane); sh.t_held = lane + 1u; }
    } else if (k == (u32)PRESS_BLUE) sh.realign_req = sh.realign_req + 1u;
    else if (k == (u32)CLICK_SECOND) {                                // (version 4) stop or start the shown host (D1)
        if (!shifted) { u32 h = sh.shown_where & 1u; sh.toggle[h] = sh.toggle[h] + 1u; }   // with shift: taken, nothing
    }
    else if (k == (u32)CLICK_GREY) sh.press_rot0 = sh.press_rot0 + 1u;
    else if (k == (u32)CLICK_RED) {
        if (shifted) sh.press_prev = sh.press_prev + 1u;
        else sh.press_next = sh.press_next + 1u;
    }
    return 1;                                                         // 62-64, 54, shift + 55: taken and ignored
}

// ---- the frame's state: the edit lanes, the OWN copies, the pattern positions, what it has seen of the words
static struct {
    u32 started, frames, count_lines, said_counts;
    // (version 4) the record key's downs last seen by a frame with the page gone (the heal, section 7); the run line's
    // own last-said sum and state, and its count (section 9); the two lines said once
    u32 away_downs, run_lines, said_run_sum, said_run_state, said_rec_down, said_healed;
    EuLane lane[2][4], own[2][4];
    eu_u8 pat[2][4];                                                  // pattern position, 0 = OWN
    u32 chosen[2];                                                    // the chosen lane per host, 0..3
    u32 turned_seen[TURNED], pick_seen, mute_seen, assign_seen, next_seen, prev_seen, rot0_seen;
    u32 ticks_seen, quiet;                                            // quiet: frames with no tick, up to QUIET_FRAMES
    u32 assigns;
    u32 flash_until;                                                  // the 2 s hint: now->ms it ends at; 0 none
    u32 flash_till_up;                                                // an assignment's: its 2 s start at the T key's up
    char flash[24];                                                   // its text: an assignment's `LANE n: C#4`
    EuKeep keep;
    char text[EU_KEEP_ROOM];                                          // the kept value's room (section 5)
} st;

static void publish(u32 h) {                                         // section 4: 14 single-word writes
    eu_u32 words[EU_LANES * 3];
    eu_pack_host(st.lane[h & 1u], words);
    eu_publish(&REC, h & 1u, words);
}

static void flash(const char* text, u32 ms) {
    u32 n = 0;
    while (text[n] && n + 1u < (u32)sizeof st.flash) { st.flash[n] = text[n]; ++n; }
    st.flash[n] = 0;
    st.flash_till_up = 0;
    st.flash_until = ms + (u32)FLASH_MS;
    if (!st.flash_until) st.flash_until = 1;
}

static int clamp(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }

// A turn of knob k (+4 with shift) by d detents on lane i of host h. Answers 1 when the lane changed.
static u32 turn_lane(u32 h, u32 i, u32 k, int d) {
    EuLane* l = &st.lane[h][i];
    d = clamp(d, -(int)TURN_MOST, (int)TURN_MOST);
    int steps = l->steps;
    switch (k) {
    case 0: {                                                         // STEPS 1..32; HITS and ROTATE lowered to fit
        int s = clamp(steps + d, 1, (int)EU_MAX_STEPS);
        if (s == steps) return 0;
        l->steps = (eu_u8)s;
        if (l->hits > s) l->hits = (eu_u8)s;
        if (l->rot >= s) l->rot = (eu_u8)(s - 1);
        st.pat[h][i] = 0;
        return 1;
    }
    case 1: {                                                         // HITS 0..steps
        int v = clamp((int)l->hits + d, 0, steps);
        if (v == l->hits) return 0;
        l->hits = (eu_u8)v; st.pat[h][i] = 0;
        return 1;
    }
    case 2: {                                                         // ROTATE 0..steps-1, around the ring
        int r = (int)l->rot + d;
        while (r < 0) r += steps;                                     // |d| <= 127: at most 128 rounds
        while (r >= steps) r -= steps;
        if (r == l->rot) return 0;
        l->rot = (eu_u8)r; st.pat[h][i] = 0;
        return 1;
    }
    case 3: {                                                         // RATE index 0..7
        int v = clamp((int)l->rate + d, 0, (int)EU_RATES - 1);
        if (v == l->rate) return 0;
        l->rate = (eu_u8)v; st.pat[h][i] = 0;
        return 1;
    }
    case 4: {                                                         // NOTE: synth 0..127; drum the pads 53..76
        int n = l->note;
        if (h) n = n < (int)PAD_LO ? (int)PAD_LO : n > (int)PAD_HI ? (int)PAD_HI : clamp(n + d, PAD_LO, PAD_HI);
        else n = clamp(n + d, 0, 127);
        if (n == l->note) return 0;
        l->note = (eu_u8)n;
        return 1;
    }
    case 5: {                                                         // VELOCITY 7, 15 .. 127
        int v = clamp((int)l->vel + 8 * d, VEL_LO, VEL_HI);
        if (v == l->vel) return 0;
        l->vel = (eu_u8)v;
        return 1;
    }
    case 6: {                                                         // ACCENT 0..7
        int v = clamp((int)l->accent + d, 0, ACCENT_HI);
        if (v == l->accent) return 0;
        l->accent = (eu_u8)v;
        return 1;
    }
    default: {                                                        // GATE 1..4 quarters of a step
        int q = (int)(l->flags & (eu_u8)EU_LANE_GATE) + 1;
        int v = clamp(q + d, 1, 4);
        if (v == q) return 0;
        l->flags = (eu_u8)((l->flags & ~(eu_u8)EU_LANE_GATE) | (u32)(v - 1));
        return 1;
    }
    }
}

// A click of the red knob (dir 1) or shift + click (dir -1) on lane i of host h (section 3, "Patterns").
static void pattern_step(u32 h, u32 i, int dir) {   // version 2: no 2 s name; eu_pat shows it (section 6)
    EuLane* l = &st.lane[h][i];
    u32 p = st.pat[h][i];
    if (p == (u32)EU_PATTERN_OWN) eu_lane_copy(&st.own[h][i], l);    // the lane as the owner left it
    if (dir > 0) p = p + 1u >= (u32)EU_PATTERNS ? 0u : p + 1u;
    else p = p ? p - 1u : (u32)EU_PATTERNS - 1u;
    st.pat[h][i] = (eu_u8)p;
    if (p == (u32)EU_PATTERN_OWN) {                                   // back: OWN's steps, hits, rotation and rate
        const EuLane* o = &st.own[h][i];
        l->steps = o->steps; l->hits = o->hits; l->rot = o->rot; l->rate = o->rate;
    } else {
        const EuPattern* e = &EU_PATTERN_LIST[p];
        l->steps = e->steps; l->hits = e->hits; l->rot = e->rot; l->rate = e->rate;
    }
}

static void lanes_loaded() {                                         // a load applied: OWN everywhere, both published
    for (u32 h = 0; h < 2u; ++h) {
        for (u32 i = 0; i < 4u; ++i) { st.pat[h][i] = 0; eu_lane_copy(&st.own[h][i], &st.lane[h][i]); }
        publish(h);
    }
}

static void keep_say(const EuKeepSay* s) {                           // section 9; the caps are the keep's
    if (s->what == (u32)EU_SAY_FORM) {
        for (u32 h = 0; h < 3u; ++h)
            if (s->hosts & (1u << h))
                op1f_log(2, LOG_FILE, 3, "euclid: the tape's euclid_lanes is not this form (answer %d, host %u): defaults, not written back", s->answer, h);
    } else if (s->what == (u32)EU_SAY_FULL) {
        op1f_log(2, LOG_FILE, 4, "euclid: the tape's values are full (answer %d): the lanes are in memory, tried again at the next edit", s->answer);
    } else if (s->what == (u32)EU_SAY_OFF) {
        op1f_log(2, LOG_FILE, 5, "euclid: the base does not keep euclid_lanes (answer %d): the lanes are in memory only", s->answer);
    }
}

static void keep_frame() {                                           // section 5, the rule in core/eu_keep.h
    u32 next = eu_keep_next(&st.keep, st.lane, st.text, (u32)sizeof st.text);
    if (next == (u32)EU_KEEP_GET) {
        int got = op1f_value_get(CARD, OP1F_KEEP_TAPE, 0, KEPT, st.text, (unsigned)sizeof st.text);
        EuKeepSay s = eu_keep_got(&st.keep, got, st.text, st.lane);
        if (s.applied) lanes_loaded();
        keep_say(&s);
    } else if (next == (u32)EU_KEEP_SET) {
        int answer = op1f_value_set(CARD, OP1F_KEEP_TAPE, 0, KEPT, st.text);
        EuKeepSay s = eu_keep_was_set(&st.keep, answer, st.text);
        keep_say(&s);
    }
}

// Everything the input function and key wrote since the last frame, applied to the lanes (section 7, "How the frame
// applies them"). Answers the hosts whose lanes changed (bit h).
static u32 apply_input(u32 ms) {
    u32 hs = sh.shown_where & 1u, changed = 0;
    u32 i = st.chosen[hs] & 3u;
    // The pick first. The frame cannot see in what order things came, so a turn, press or click in the same frame as
    // a T key edits the newly chosen lane, even one made just before the T key (README, "Known limits").
    u32 w = sh.pick;
    if (w != st.pick_seen) {                                          // a new pick ends a 2 s message already let go
        st.pick_seen = w; i = st.chosen[hs] = w & 3u;
        if (!st.flash_till_up) st.flash_until = 0;
    }
    for (u32 k = 0; k < (u32)TURNED; ++k) {
        u32 t = sh.turned[k];
        int d = (int)(t - st.turned_seen[k]);
        st.turned_seen[k] = t;
        if (d && turn_lane(hs, i, k, d)) changed |= 1u << hs;
    }
    w = sh.mute;
    u32 flips = (w ^ st.mute_seen) & 15u;                             // each lane toggled an odd number of times
    st.mute_seen = w;
    for (u32 j = 0; j < 4u; ++j)
        if (flips & (1u << j)) st.lane[hs][j].flags = (eu_u8)(st.lane[hs][j].flags ^ (eu_u8)EU_LANE_MUTED);
    if (flips) changed |= 1u << hs;
    w = sh.press_rot0;
    if (w != st.rot0_seen) {
        st.rot0_seen = w;
        if (st.lane[hs][i].rot) { st.lane[hs][i].rot = 0; st.pat[hs][i] = 0; changed |= 1u << hs; }
    }
    for (u32 dir = 0; dir < 2u; ++dir) {
        u32 now = dir ? sh.press_prev : sh.press_next, n = now - (dir ? st.prev_seen : st.next_seen);
        if (dir) st.prev_seen = now; else st.next_seen = now;
        if (n > (u32)PRESS_MOST) n = PRESS_MOST;
        for (u32 j = 0; j < n; ++j) pattern_step(hs, i, dir ? -1 : 1);
        if (n) changed |= 1u << hs;
    }
    w = sh.assign;
    if (w != st.assign_seen) {
        u32 serials = ((w >> 16) - (st.assign_seen >> 16)) & 0xFFFFu;
        st.assign_seen = w;
        st.assigns = st.assigns + serials;
        u32 h = (w >> 15) & 1u, lane = (w >> 8) & 3u, note = w & 127u;
        st.lane[h][lane].note = (eu_u8)note;
        char said[sizeof st.flash];
        eu_text_lane_note(said, (u32)sizeof said, lane + 1u, h, note);
        flash(said, ms);
        st.flash_till_up = 1;                                         // PLAY A KEY OR MIDI NOTE outranks it while T is held
        changed |= 1u << h;
    }
    if (changed) eu_keep_edited(&st.keep);
    return changed;
}

// ==== THE PAGE (section 6, version 2) ==============================================================================
// A picture page: euclid-page.svg holds the still parts and every word, the words as text placeholders (op1f_text_set);
// the rings change with the steps and the play position, so they are painted over it every frame (op1f_paint_mask
// dots, op1f_paint_line marks 1 px wide), with no hold. The chosen lane is the one large ring; the four lanes are the
// small rings T1 to T4 in the bottom row. The page shows the lanes of host `shown_where`, the top row in the layer
// `now->shift` chooses (read once a frame). A show is called only when it changes what is shown; each text keeps the
// text it shows and is set only when the text made differs. Without the picture, with a part of it missing, or when
// the base does not take it, the page is painted whole (op1f_paint_text for the words) on the base's blank page.
// What the page reads: st.lane / st.pat / st.chosen, st.flash / st.flash_until, st.quiet, REC (the frame's own
// records: the rotated masks and first hits), sh.t_held, sh.shown_where, sh.shown_how, sh.pos_word[]; (version 4)
// sh.run_word and sh.toggle[h] for the page's guess of the stop state. It writes nothing the other threads read.
static const char PAGE_PICTURE[] = "euclid-page.svg";
static const unsigned PC_BLUE = OP1F_COLOUR(0x3c, 0x60, 0x87), PC_DARKBLUE = OP1F_COLOUR(0x2b, 0x42, 0x61);
static const unsigned PC_BROWN = OP1F_COLOUR(0x8a, 0x65, 0x3c), PC_UMBER = OP1F_COLOUR(0x5e, 0x55, 0x4b);
static const unsigned PC_LIGHT = OP1F_COLOUR(0xcd, 0xd0, 0xc2), PC_GREY = OP1F_COLOUR(0xa2, 0xa4, 0xa6);
static const unsigned PC_DARK1 = OP1F_COLOUR(0x5b, 0x66, 0x70), PC_DARK2 = OP1F_COLOUR(0x37, 0x3d, 0x42);
static const unsigned PC_RED = OP1F_COLOUR(0xe5, 0x28, 0x17), PC_DARKRED = OP1F_COLOUR(0x9e, 0x17, 0x10);

// The texts: the picture's placeholders (page/parts.json: id, room, alignment; host/text_fit.py holds this table to
// it), and where the painted page puts each (x, y; the base's letters at scale 2: 14 px tall, 12 px a letter).
enum { T_V1, T_V2, T_V3, T_V4, T_PAT, T_NOTE, T_MSG, TEXTS, PAGE_TEXT_ROOM = 32, PAINT_SCALE = 2 };
struct PageText { char id[8]; unsigned short room; eu_u8 align; unsigned short x; eu_u8 y; unsigned short colour; };
static const PageText PAGE_TEXT[TEXTS] = {
    { "eu_v1", 115, OP1F_LEFT, 4, 4, PC_BLUE },        { "eu_v2", 48, OP1F_LEFT, 124, 4, PC_BROWN },
    { "eu_v3", 40, OP1F_LEFT, 244, 4, PC_LIGHT },      { "eu_v4", 72, OP1F_LEFT, 364, 4, PC_RED },
    { "eu_pat", 104, OP1F_RIGHT, 477, 40, PC_GREY },   { "eu_note", 90, OP1F_CENTRE, 240, 100, PC_LIGHT },
    { "eu_msg", 265, OP1F_LEFT, 4, 203, PC_LIGHT },
};
// The parts shown and hidden: the top row's two layers, MUTED, each small ring's chosen circle and mute slash, the
// bottom line's two hint groups; (version 4) knob 2's hint, `PUSH: STOP` or `PUSH: START` without shift, and the
// stopped mark `STOPPED` in the large ring.
enum { S_TOP_MAIN, S_TOP_SHIFT, S_MUTED, S_TSEL, S_TMUTE = S_TSEL + 4, S_BOT_MAIN = S_TMUTE + 4, S_BOT_SHIFT,
       S_K2_STOP, S_K2_START, S_STOPPED, SHOWS };
static const char SHOW_ID[SHOWS][13] = { "eu_top_main", "eu_top_shift", "eu_muted", "eu_tsel_0", "eu_tsel_1",
                                         "eu_tsel_2", "eu_tsel_3", "eu_tmute_0", "eu_tmute_1", "eu_tmute_2",
                                         "eu_tmute_3", "eu_bot_main", "eu_bot_shift", "eu_k2_stop", "eu_k2_start",
                                         "eu_stopped" };
static_assert(TEXTS + SHOWS == 23, "the picture's 23 parts (section 6, version 4)");
// The painted page's labels (the picture draws its own), by layer, under the values; and its other words.
static const char PAGE_LABEL[2][4][8] = { { "STEPS", "HITS", "ROTATE", "RATE" }, { "NOTE", "VEL", "ACCENT", "GATE" } };
static const unsigned short PAGE_LABEL_COLOUR[4] = { PC_DARKBLUE, PC_UMBER, PC_DARK1, PC_DARKRED };
static const char PAGE_LANE[4][2] = { "1", "2", "3", "4" };
enum { LABEL_Y = 22, LANE_X = 4, LANE_DX = 24, LANE_Y = 40, MUTED_X = 240, MUTED_Y = 120, STOPPED_Y = 138 };
// The rings (section 6, "Field" and "Marks"): places from core/eu_tables.h with the page's own centres.
enum { RING_X = 240, RING_Y = 117, RING_R = 64, HEAD_IN = 50, HEAD_OUT = 56, START_IN = 71, START_OUT = 78,
       ACC_TIP = 79, ACC_BASE = 71, ACC_HALF = 5, SMALL_Y = 206, SMALL_R = 9 };
enum { D_HIT = 9, D_SOFT = 7, D_REST = 5, D_NOW_HIT = 11, D_NOW_REST = 7, D_SMALL_HIT = 3, D_SMALL_NOW = 5 };
static const unsigned char SMALL_X[4] = { 31, 84, 137, 190 };

static struct {
    void* doc;                                                        // op1f_picture's answer
    void* node[SHOWS];
    u32 asked, up, shown, told_refused;                               // up: the picture's page, every part found
    char val[4][8];                                                   // the text each of eu_v1..eu_v4 shows; "\1" none yet
    char pat[12], note[8], msg[PAGE_TEXT_ROOM];                       // eu_pat's, eu_note's, eu_msg's
} pg;

static void page_copy(char* to, const char* from, u32 room) {
    u32 n = 0;
    while (from[n] && n + 1u < room) { to[n] = from[n]; ++n; }
    to[n] = 0;
}

static u32 page_same(const char* a, const char* b) {
    u32 n = 0;
    while (a[n] && a[n] == b[n]) ++n;
    return a[n] == b[n];
}

// The text t (T_V1..T_NOTE) of host h's page shows in layer `shift`, into out (PAGE_TEXT_ROOM bytes).
static void page_text_of(u32 t, u32 h, u32 shift, char* out) {
    const u32 room = PAGE_TEXT_ROOM;
    const EuLane* l = &st.lane[h][st.chosen[h] & 3u];
    switch (t) {
    case T_V1: if (shift) eu_text_note(out, room, h, l->note); else eu_text_number(out, room, l->steps); break;
    case T_V2: eu_text_number(out, room, shift ? l->vel : l->hits); break;
    case T_V3: eu_text_number(out, room, shift ? l->accent : l->rot); break;
    case T_V4: if (shift) eu_text_gate(out, room, (l->flags & (u32)EU_LANE_GATE) + 1u); else eu_text_rate(out, room, l->rate); break;
    case T_PAT: {                                                     // the pattern's full name; none on the lane's own
        u32 p = st.pat[h][st.chosen[h] & 3u];
        if (p && p < (u32)EU_PATTERNS) page_copy(out, EU_PATTERN_LIST[p].name, room);
        else out[0] = 0;
        break;
    }
    default: eu_text_note(out, room, h, l->note); break;              // T_NOTE
    }
}

// The bottom line's message, highest priority first (section 6): SEQ OFF; no ticks for QUIET_FRAMES frames; a T key
// held; for 2 s from the T key's up after an assignment, `LANE n: C#4`. Empty when none is due: then a hint group
// shows. `t_held` is read once.
static void page_line(char* out) {
    u32 held = sh.t_held;
    if (held > 4u) held = 0;
    const char* m = "";
    if (sh.shown_how & (u32)OP1F_SHOWN_OFF) m = held ? "SEQ KEY: ON TO SET NOTES" : "SEQ OFF: PRESS SEQ KEY";
    else if (st.quiet >= (u32)QUIET_FRAMES) m = "NO TICKS: PRESS PLAY";
    else if (held) m = "PLAY A KEY OR MIDI NOTE";
    else if (st.flash_until) m = st.flash;
    page_copy(out, m, PAGE_TEXT_ROOM);
}

static char* page_cache(u32 t, u32* room) {                          // the text t shows, and its room
    if (t < 4u) { *room = (u32)sizeof pg.val[0]; return pg.val[t]; }
    if (t == (u32)T_PAT) { *room = (u32)sizeof pg.pat; return pg.pat; }
    if (t == (u32)T_NOTE) { *room = (u32)sizeof pg.note; return pg.note; }
    *room = (u32)sizeof pg.msg;
    return pg.msg;
}

static void page_put(u32 t, const char* text) {                     // text t set only when it differs from its own
    u32 room;
    char* had = page_cache(t, &room);
    if (page_same(text, had)) return;
    const PageText* p = &PAGE_TEXT[t];
    if (op1f_text_set(pg.doc, p->id, text, (int)p->room, p->align)) { page_copy(had, text, room); return; }
    if (!pg.told_refused) {                                           // tried again at the next frame, said once
        pg.told_refused = 1;
        op1f_log(2, LOG_FILE, 7, "euclid: the base did not take the text of %s", p->id);
    }
}

static void page_show(u32 k, u32 on) {
    if (((pg.shown >> k) & 1u) == on) return;
    pg.shown ^= 1u << k;
    op1f_show(pg.node[k], (int)on);
}

// The picture's page brought to the state: only what changed is called. stopped: the page's guess (page_frame).
static void page_update(u32 h, u32 shift, u32 stopped) {
    u32 c = st.chosen[h] & 3u;
    char text[PAGE_TEXT_ROOM];
    page_line(text);
    u32 hint = text[0] ? 0u : 1u;                                     // no message: a hint group shows
    page_put(T_MSG, text);
    page_show(S_TOP_MAIN, shift ^ 1u);
    page_show(S_TOP_SHIFT, shift);
    page_show(S_BOT_MAIN, hint & (shift ^ 1u));
    page_show(S_BOT_SHIFT, hint & shift);
    page_show(S_MUTED, (st.lane[h][c].flags & (u32)EU_LANE_MUTED) ? 1u : 0u);
    page_show(S_K2_STOP, (shift | stopped) ^ 1u);                     // (version 4) knob 2's hint: none with shift
    page_show(S_K2_START, (shift ^ 1u) & stopped);
    page_show(S_STOPPED, stopped);                                    // both layers, under any message
    for (u32 i = 0; i < 4u; ++i) {
        page_show(S_TSEL + i, i == c ? 1u : 0u);
        page_show(S_TMUTE + i, (st.lane[h][i].flags & (u32)EU_LANE_MUTED) ? 1u : 0u);
    }
    for (u32 t = 0; t < (u32)T_MSG; ++t) {
        page_text_of(t, h, shift, text);
        page_put(t, text);
    }
}

// Once: the picture made and every part found, then set to the state before the page is asked for. Answers the
// document to stand in with: the picture's, or 0 for the base's blank page, painted.
static void* page_make(u32 h, u32 shift, u32 stopped) {
    pg.asked = 1;
    pg.doc = op1f_picture(CARD, PAGE_PICTURE);
    u32 missing = 0;
    const char* first = 0;
    if (!pg.doc) {
        missing = (u32)TEXTS + (u32)SHOWS;
        first = PAGE_TEXT[0].id;
    } else {
        for (u32 t = 0; t < (u32)TEXTS; ++t)
            if (!op1f_node(pg.doc, PAGE_TEXT[t].id)) { ++missing; if (!first) first = PAGE_TEXT[t].id; }
        for (u32 k = 0; k < (u32)SHOWS; ++k) {
            pg.node[k] = op1f_node(pg.doc, SHOW_ID[k]);
            if (!pg.node[k]) { ++missing; if (!first) first = SHOW_ID[k]; }
        }
    }
    if (missing) {
        op1f_log(2, LOG_FILE, 5, "euclid: picture %s lacks %u part(s) (first: %s): its page is painted", PAGE_PICTURE, missing, first);
        return 0;
    }
    pg.shown = (1u << SHOWS) - 1u;                                    // every part drawn visible
    for (u32 t = 0; t < (u32)TEXTS; ++t) {
        u32 room;
        char* had = page_cache(t, &room);
        had[0] = 1; had[1] = 0;                                       // no text equals it: every text set once
    }
    pg.up = 1;
    page_update(h, shift, stopped);
    return pg.doc;
}

// ---- painting (L4:74): every frame the page is shown with a canvas
static void page_disc(void* c, int x, int y, u32 d, unsigned colour) {   // a disc of d px (2..11) centred on (x, y)
    int half = (int)(d >> 1);
    op1f_paint_mask(c, x - half, y - half, (int)d, (int)d, EU_DISC + EU_DISC_AT[d - (u32)EU_DISC_MIN], (int)d, colour);
}

// k 1 px lines side by side (k 1..3): shifted 1 px in x for a steep line, in y for a flat one; offsets 0, +1 for
// two, -1, 0, +1 for three.
static void page_lines(void* c, int x0, int y0, int x1, int y1, u32 k, unsigned colour) {
    int ax = x1 - x0, ay = y1 - y0;
    if (ax < 0) ax = -ax;
    if (ay < 0) ay = -ay;
    int sx = ax <= ay ? 1 : 0, sy = 1 - sx, o = k == 3u ? -1 : 0;
    for (u32 j = 0; j < k; ++j, ++o)
        op1f_paint_line(c, x0 + o * sx, y0 + o * sy, x1 + o * sx, y1 + o * sy, 1, colour);
}

// A radial mark on the large ring at step i of n, from radius r0 to r1, k lines wide.
static void page_radial(void* c, int r0, int r1, u32 n, u32 i, u32 k, unsigned colour) {
    page_lines(c, RING_X + eu_ring_dx(r0, (int)n, (int)i), RING_Y - eu_ring_dy(r0, (int)n, (int)i),
               RING_X + eu_ring_dx(r1, (int)n, (int)i), RING_Y - eu_ring_dy(r1, (int)n, (int)i), k, colour);
}

// The large ring of host h's chosen lane: a dot a step (hits 9 px, or 7 with shift and ACCENT but the accented one;
// rests 5 px; the current step lightgrey, 11 on a hit, 7 on a rest); the red playhead inside (2 lines); the grey start
// mark outside at step ROTATE (3 lines), or with shift the grey accent mark on the accented hit (2 lines). Muted:
// umber hits, darkblue rests, a grey current step, a darkred playhead. At most 32 + 2 + 3 = 37 calls. pos_word: the
// frame's one read of sh.pos_word[h], so both rings show the same step. (version 4) stopped: no current step and no
// playhead (the position taken as 32, none): at most 35 calls.
static void page_large(void* c, u32 h, u32 shift, u32 pos_word, u32 stopped) {
    u32 i = st.chosen[h] & 3u;
    const EuLane* l = &st.lane[h][i];
    u32 n = l->steps;
    if (n < 1u || n > (u32)EU_RING_MAX) return;
    u32 mask = REC.rec[h][i][0], one = eu_w1_one_step(REC.rec[h][i][1]);
    u32 pos = stopped ? 32u : (pos_word >> (5u * i)) & 31u, muted = (l->flags & (u32)EU_LANE_MUTED) ? 1u : 0u;
    unsigned hit_c = muted ? PC_UMBER : PC_BROWN, rest_c = muted ? PC_DARKBLUE : PC_BLUE;
    unsigned now_c = muted ? PC_GREY : PC_LIGHT, head_c = muted ? PC_DARKRED : PC_RED;
    u32 accent = shift && l->accent && mask ? 1u : 0u;
    for (u32 j = 0; j < n; ++j) {
        u32 hit = (mask >> j) & 1u, now = j == pos;
        u32 d = hit ? (now ? (u32)D_NOW_HIT : accent && j != one ? (u32)D_SOFT : (u32)D_HIT) : now ? (u32)D_NOW_REST : (u32)D_REST;
        page_disc(c, RING_X + eu_ring_dx(RING_R, (int)n, (int)j), RING_Y - eu_ring_dy(RING_R, (int)n, (int)j), d,
                  now ? now_c : hit ? hit_c : rest_c);
    }
    if (pos < n) page_radial(c, HEAD_OUT, HEAD_IN, n, pos, 2, head_c);   // none while pos >= the frame's own steps
    if (!shift) {
        if (mask) page_radial(c, START_IN, START_OUT, n, l->rot, 3, PC_GREY);
    } else if (accent) {                                              // an open V, tip outward; the tangent from the table
        int tx = RING_X + eu_ring_dx(ACC_TIP, (int)n, (int)one), ty = RING_Y - eu_ring_dy(ACC_TIP, (int)n, (int)one);
        int bx = RING_X + eu_ring_dx(ACC_BASE, (int)n, (int)one), by = RING_Y - eu_ring_dy(ACC_BASE, (int)n, (int)one);
        int ax = eu_ring_dy(ACC_HALF, (int)n, (int)one), ay = eu_ring_dx(ACC_HALF, (int)n, (int)one);
        op1f_paint_line(c, bx + ax, by + ay, tx, ty, 1, PC_GREY);
        op1f_paint_line(c, bx - ax, by - ay, tx, ty, 1, PC_GREY);
    }
}

// The small rings of host h: for a lane not chosen, a 3 px dot a hit (grey, darkgrey1 muted) and the current step
// 5 px (lightgrey, grey muted); for the chosen lane only its current dot. At most 3 x 32 + 1 = 97 calls. (version 4)
// stopped: no current dot (the position taken as 32): at most 96.
static void page_small(void* c, u32 h, u32 pos_word, u32 stopped) {
    u32 chosen = st.chosen[h] & 3u;
    for (u32 i = 0; i < 4u; ++i, pos_word >>= 5) {
        const EuLane* l = &st.lane[h][i];
        u32 n = l->steps;
        if (n < 1u || n > (u32)EU_RING_MAX) continue;
        u32 mask = REC.rec[h][i][0], pos = stopped ? 32u : pos_word & 31u, muted = (l->flags & (u32)EU_LANE_MUTED) ? 1u : 0u;
        int cx = SMALL_X[i];
        for (u32 j = 0; j < n; ++j) {
            u32 now = j == pos;
            if (!now && (i == chosen || !((mask >> j) & 1u))) continue;
            page_disc(c, cx + eu_ring_dx(SMALL_R, (int)n, (int)j), SMALL_Y - eu_ring_dy(SMALL_R, (int)n, (int)j),
                      now ? (u32)D_SMALL_NOW : (u32)D_SMALL_HIT, now ? (muted ? PC_GREY : PC_LIGHT) : muted ? PC_DARK1 : PC_GREY);
        }
    }
}

static void page_paint_text(void* c, const char* text, int x, int y, u32 align, unsigned colour) {
    int n = 0;
    while (text[n]) ++n;
    if (!n) return;
    int w = (6 * n - 1) * PAINT_SCALE;                                // as op1f_paint_text measures it
    if (align == (u32)OP1F_RIGHT) x -= w;
    else if (align == (u32)OP1F_CENTRE) x -= w >> 1;
    op1f_paint_text(c, x, y, text, colour, PAINT_SCALE);
}

// The painted page: the words of the picture in the base's own letters at scale 2, the lanes as numbers, no small
// rings and no knob hints. At most 16 texts; (version 4) 17 with `STOPPED` (lightgrey, under MUTED) while stopped.
static void page_paint(void* c, u32 h, u32 shift, u32 stopped) {
    char text[PAGE_TEXT_ROOM];
    for (u32 t = 0; t < (u32)T_MSG; ++t) {                            // the four values, the pattern, the note
        const PageText* p = &PAGE_TEXT[t];
        page_text_of(t, h, shift, text);
        page_paint_text(c, text, p->x, p->y, p->align, p->colour);
    }
    for (u32 k = 0; k < 4u; ++k) page_paint_text(c, PAGE_LABEL[shift][k], PAGE_TEXT[k].x, LABEL_Y, OP1F_LEFT, PAGE_LABEL_COLOUR[k]);
    u32 chosen = st.chosen[h] & 3u;
    for (u32 i = 0; i < 4u; ++i) {
        u32 muted = st.lane[h][i].flags & (u32)EU_LANE_MUTED;
        page_paint_text(c, PAGE_LANE[i], LANE_X + LANE_DX * (int)i, LANE_Y, OP1F_LEFT, i == chosen ? PC_LIGHT : muted ? PC_DARK1 : PC_GREY);
    }
    if (st.lane[h][chosen].flags & (u32)EU_LANE_MUTED) page_paint_text(c, "MUTED", MUTED_X, MUTED_Y, OP1F_CENTRE, PC_GREY);
    if (stopped) page_paint_text(c, "STOPPED", MUTED_X, STOPPED_Y, OP1F_CENTRE, PC_LIGHT);
    const PageText* m = &PAGE_TEXT[T_MSG];
    page_line(text);
    if (text[0]) page_paint_text(c, text, m->x, m->y, m->align, m->colour);
    else page_paint_text(c, shift ? "T1-T4: MUTE" : "HOLD T+KEY: NOTE   SHIFT: MORE", m->x, m->y, m->align, PC_DARK1);
}

static void page_frame(const Op1fFrame* now) {
    u32 h = sh.shown_where & 1u, shift = now->shift ? 1u : 0u;      // shift read once, in the frame it changes
    // (version 4) the page's guess of host h's stop state (sections 2, 6): run_word read once, then toggle[h] once; the
    // clicks the tick has not taken yet flip what it published, so a click shows in the frame after it, ticks or not
    u32 run = sh.run_word, toggles = sh.toggle[h];
    u32 stopped = ((run >> h) & 1u) ^ ((toggles - (run >> (8u + 8u * h))) & 1u);
    if (!pg.asked) {                                                  // once: the picture's page, or the blank page painted
        void* doc = page_make(h, shift, stopped);
        if (op1f_page_stand_in(CARD, ASK, doc)) {
            op1f_log(3, LOG_FILE, 1, doc ? "euclid: its page stands in (picture)" : "euclid: its page stands in (painted)");
        } else {                                                      // asked once only: painted when it is shown
            pg.up = 0;
            op1f_log(2, LOG_FILE, 1, "euclid: the base did not take its page");
        }
    }
    if (pg.up) page_update(h, shift, stopped);                        // every frame, shown or not: no stale first frame
    if (now->page != CARD || !now->canvas) return;
    if (!pg.up) page_paint(now->canvas, h, shift, stopped);
    u32 pos_word = sh.pos_word[h];                                    // read once: the large and small rings agree
    page_large(now->canvas, h, shift, pos_word, stopped);
    if (pg.up) page_small(now->canvas, h, pos_word, stopped);         // the painted page has no small rings
}
// ==== END OF THE PAGE ==============================================================================================

// (version 4) The record key, once a frame (section 7, the heal; section 9, the lines said once). Record's down always
// leaves the page (probe A), so its UP may never come here: a frame with the page gone keeps the downs it sees; a
// frame with the page up clears bit 0 only for a DOWN such a frame has seen, whose UP never came. A DOWN no frame saw
// with the page gone (a key really held) is left alone.
static void record_key_frame() {
    u32 r = sh.rec_key;
    if (r >> REC_DOWNS_AT && !st.said_rec_down) {
        st.said_rec_down = 1;
        op1f_log(3, LOG_FILE, 8, "euclid: the record key came down (mine %u)", (r & (u32)REC_MINE) ? 1u : 0u);
    }
    if (!(sh.shown_how & (u32)OP1F_SHOWN_UP)) { st.away_downs = r >> REC_DOWNS_AT; return; }
    if (!(r & (u32)REC_DOWN) || (r >> REC_DOWNS_AT) != st.away_downs) return;
    u32 healed = 0;
    u32 was = op1f_mask();                                            // one masked read and write of bit 0 only
    r = sh.rec_key;
    if ((r & (u32)REC_DOWN) && (r >> REC_DOWNS_AT) == st.away_downs) { sh.rec_key = r & ~(u32)REC_DOWN; healed = 1; }
    op1f_unmask(was);
    if (healed && !st.said_healed) {
        st.said_healed = 1;
        op1f_log(2, LOG_FILE, 9, "euclid: the record key's up did not come: cleared at the page's entry");
    }
}

extern "C" void euclid_frame(const Op1fFrame* now) OP1F_NAMED("euclid_frame");
extern "C" void euclid_frame(const Op1fFrame* now) {
    if (now->bytes < (u32)FRAME_LEVEL_4) return;
    if (!st.started) {                                                // the defaults, published on the first call
        st.started = 1;
        for (u32 h = 0; h < 2u; ++h) {
            eu_keep_defaults(st.lane[h], h);
            for (u32 i = 0; i < 4u; ++i) { st.pat[h][i] = 0; eu_lane_copy(&st.own[h][i], &st.lane[h][i]); }
            publish(h);
        }
        for (u32 k = 0; k < (u32)TURNED; ++k) st.turned_seen[k] = sh.turned[k];
        st.pick_seen = sh.pick; st.mute_seen = sh.mute; st.assign_seen = sh.assign;
        st.next_seen = sh.press_next; st.prev_seen = sh.press_prev; st.rot0_seen = sh.press_rot0;
        st.ticks_seen = sh.ticks;
    }
    if (!(sh.shown_how & (u32)OP1F_SHOWN_UP)) sh.t_held = 0;          // the page is gone: no T key is held on it
    record_key_frame();                                               // (version 4) the heal and its lines
    u32 t = sh.told;                                                  // changed runs on this thread, never inside this call
    sh.told = 0;
    if (t & (1u << OP1F_KEPT_LOADED)) eu_keep_told(&st.keep, (u32)OP1F_KEPT_LOADED);
    if (t & (1u << OP1F_KEPT_MADE)) eu_keep_told(&st.keep, (u32)OP1F_KEPT_MADE);
    u32 changed = apply_input(now->ms);
    for (u32 h = 0; h < 2u; ++h) if (changed & (1u << h)) publish(h);
    keep_frame();
    if (st.flash_until && st.flash_till_up) {                         // held on until the T key is let go
        if (sh.t_held) { st.flash_until = now->ms + (u32)FLASH_MS; if (!st.flash_until) st.flash_until = 1; }
        else st.flash_till_up = 0;
    }
    if (st.flash_until && (int)(st.flash_until - now->ms) <= 0) st.flash_until = 0;
    u32 seen = sh.ticks;
    if (seen != st.ticks_seen) { st.ticks_seen = seen; st.quiet = 0; }
    else if (st.quiet < (u32)QUIET_FRAMES) ++st.quiet;
    page_frame(now);
    if (++st.frames >= (u32)PERIOD_FRAMES) {                          // section 9: the counts, when one changed
        st.frames = 0;
        u32 ticks = sh.ticks, ons = sh.ons, offs = sh.offs, refused = sh.refused, late = sh.late, gaps = sh.gaps;
        u32 rr = sh.rec_refused, realigns = sh.realigns, stops = sh.stops, assigns = st.assigns;
        u32 sum = ticks + ons + offs + refused + late + gaps + rr + realigns + stops + assigns;
        if (sum != st.said_counts && st.count_lines < (u32)COUNT_LINES) {
            st.said_counts = sum;
            ++st.count_lines;
            u32 h = sh.shown_where & 1u;
            const EuLane* l = st.lane[h];
            op1f_log(3, LOG_FILE, 6, "euclid: ticks %u, on %u off %u, refused %u, late %u, gaps %u, records refused %u, realigns %u, assigns %u, stops %u, host %u, masks %x %x %x %x",
                     ticks, ons, offs, refused, late, gaps, rr, realigns, assigns, stops, h,
                     eu_mask(l[0].hits, l[0].steps, l[0].rot), eu_mask(l[1].hits, l[1].steps, l[1].rot),
                     eu_mask(l[2].hits, l[2].steps, l[2].rot), eu_mask(l[3].hits, l[3].steps, l[3].rot));
        }
        // (version 4, R4, R15) the run line: right after the counts line's check, said or not, ticks or not, when one
        // of its values moved since it was last said. Its counts only grow, so their sum tells; the stopped bits and
        // the clock go both ways, so they are compared as one word of their own (a start by a click moves `stopped`
        // down by one and `clicks` up by one, which a sum alone would miss).
        u32 run = sh.run_word, s0 = run & 1u, s1 = (run >> 1) & 1u, clicks = sh.clicks, armed = sh.armed, back = sh.back;
        u32 record = sh.rec_key >> REC_DOWNS_AT, clock = sh.clock_word >> 16, turns = sh.turns;
        u32 run_sum = clicks + armed + back + record + turns, run_state = s0 | s1 << 1 | clock << 2;
        if ((run_sum != st.said_run_sum || run_state != st.said_run_state) && st.run_lines < (u32)RUN_LINES) {
            st.said_run_sum = run_sum; st.said_run_state = run_state;
            ++st.run_lines;
            op1f_log(3, LOG_FILE, 10, "euclid: run: stopped %u %u, clicks %u, armed %u, back %u, record %u, clock %u, turns %u",
                     s0, s1, clicks, armed, back, record, clock, turns);
        }
    }
}
