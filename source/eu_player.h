// euclid: the player (DESIGN.md sections 2 to 4). The edit lane, the published record and its packing, the tick's
// state EuRun (one for both hosts), and eu_tick, which runs the step clock and all eight lanes and RETURNS the note
// actions to do, in order: every off before the ons, each on preceded by the end of a note its lane or another lane of
// the host holds. eu_tick calls nothing. eu_perform (a template over the pack's own note calls, so the calls stay
// direct) does the actions with the epoch rule of section 4 steps 3 to 5.
// (version 4) The tick also owns each host's stop state (section 3, "stop and start"): it takes the clicks and the
// armed starts by counter (EuTickIn toggle, arm), runs the armed wait and the armed counts, D6's watch
// (eu_back_to_stopped, one call under EU_BACK_TO_STOPPED) and publishes the state as EuActions.run_word.
// Same rules as eu_rule.h: no includes but eu_rule.h, no library call, no division or modulo, no float, no 64-bit
// type, no heap, no constructor, no struct copy. EuRun works from all zero (static data): the first tick sets it up.
#ifndef EU_PLAYER_H
#define EU_PLAYER_H

#include "eu_rule.h"

#ifndef EU_PLAYER_TYPES_DEFINED
#define EU_PLAYER_TYPES_DEFINED
typedef unsigned short eu_u16;
typedef short eu_s16;
#endif

// The host sim's hook on the two bounded loops: kind 0 the step rounds of one lane in one advance (at most 8), kind 1
// the subtractions of a rate change (at most 16). Nothing on the unit.
#ifndef EU_LOOP_SEEN
#define EU_LOOP_SEEN(kind, rounds) ((void)0)
#endif

// (version 4) D6, the lead's rule open to the owner's veto: an instrument started by an armed start goes back to
// stopped when the tape stops. Built with -DEU_BACK_TO_STOPPED=0 the one call is gone and with it D6, nothing else.
#ifndef EU_BACK_TO_STOPPED
#define EU_BACK_TO_STOPPED 1
#endif

enum {
    EU_LANES = 4, EU_HOSTS = 2, EU_PULSE_BEAT = 96, EU_PULSE_PHASE = 192, EU_PULSE_EIGHTH = 48,
    EU_NONE = 0xFF,                          // a lane's `sounding` with no note
    EU_LANE_GATE = 3, EU_LANE_MUTED = 4,     // EuLane.flags: bits 0-1 gate quarters - 1, bit 2 muted
    EU_ACTIONS = 12,                         // room in EuActions; eu_tick makes at most 11 (section 4: 4 + 4 + 3)
    EU_GAP_MS = 100,
    EU_CLOCK_OWN = 0,                        // OP1F_CLOCK_OWN (H:600); (version 4) the pack asserts they agree
    EU_CLOCK_TAPE = 1,                       // OP1F_CLOCK_TAPE (H:600); the pack asserts they agree
    EU_ARM_WAIT = 48                         // (version 4) an armed start's count: pulses (an eighth)
};

// ---- The edit lane (section 2), owned by the frame: 8 bytes of u8.
#ifndef EU_LANE_DEFINED
#define EU_LANE_DEFINED
struct EuLane {
    eu_u8 steps;     // 1..32
    eu_u8 hits;      // 0..steps
    eu_u8 rot;       // 0..steps-1
    eu_u8 rate;      // index 0..7 into EU_RATE_PULSES
    eu_u8 note;      // 0..127
    eu_u8 vel;       // 7..127, 8n-1
    eu_u8 accent;    // 0..7
    eu_u8 flags;     // bits 0-1 gate quarters - 1, bit 2 muted
};
#endif

// ---- The published record (section 2): rec[2][4][3] and rec_seq[2], written by the frame, read by the tick.
struct EuRecords {
    volatile eu_u32 rec[EU_HOSTS][EU_LANES][3];
    volatile eu_u32 rec_seq[EU_HOSTS];
};

// Record word fields.
static inline eu_u32 eu_w1_steps(eu_u32 w1) { return (w1 & 31u) + 1u; }
static inline eu_u32 eu_w1_one_step(eu_u32 w1) { return (w1 >> 5) & 31u; }
static inline eu_u32 eu_w1_note(eu_u32 w1) { return (w1 >> 10) & 127u; }
static inline eu_u32 eu_w1_muted(eu_u32 w1) { return (w1 >> 17) & 1u; }
static inline eu_u32 eu_w2_len(eu_u32 w2) { return w2 & 255u; }
static inline eu_u32 eu_w2_gate(eu_u32 w2) { return (w2 >> 8) & 255u; }
static inline eu_u32 eu_w2_v_one(eu_u32 w2) { return (w2 >> 16) & 127u; }
static inline eu_u32 eu_w2_v_other(eu_u32 w2) { return (w2 >> 23) & 127u; }

// One lane packed into its three words (the frame; a multiply is allowed there). Out-of-range values are held in
// range, so whatever the frame holds the tick gets a lane it can step: steps 1..32, rate & 7, note & 127.
static inline void eu_pack_lane(const EuLane* l, eu_u32* w) {
    eu_u32 steps = l->steps < 1 ? 1u : l->steps > EU_MAX_STEPS ? (eu_u32)EU_MAX_STEPS : l->steps;
    eu_u32 hits = l->hits > steps ? steps : l->hits;
    eu_u32 rot = l->rot >= steps ? 0u : l->rot;
    eu_u32 len = EU_RATE_PULSES[l->rate & 7u];
    eu_u32 vel = l->vel > 127 ? 127u : l->vel < 1 ? 1u : l->vel;
    eu_u32 accent = l->accent > 7 ? 7u : l->accent;
    eu_u32 quarters = (l->flags & (eu_u32)EU_LANE_GATE) + 1u;
    eu_u32 mask = eu_mask(hits, steps, rot);
    eu_u32 v_other = (vel * (8u - accent)) >> 3;
    if (v_other < 1u) v_other = 1u;
    w[0] = mask;
    w[1] = (steps - 1u) | eu_first_hit(mask) << 5 | (l->note & 127u) << 10 | ((l->flags >> 2) & 1u) << 17;
    w[2] = len | ((len >> 2) * quarters) << 8 | vel << 16 | v_other << 23;
}

// A host's four lanes as the 12 words of its record.
static inline void eu_pack_host(const EuLane* lanes, eu_u32* words) {
    for (eu_u32 i = 0; i < (eu_u32)EU_LANES; ++i) eu_pack_lane(&lanes[i], &words[i * 3u]);
}

// The frame publishes host h's 12 words: rec_seq odd, the words, rec_seq even again (14 single-word writes).
static inline void eu_publish(EuRecords* r, eu_u32 h, const eu_u32* words) {
    if (h >= (eu_u32)EU_HOSTS) return;
    r->rec_seq[h] = r->rec_seq[h] + 1u;
    for (eu_u32 i = 0; i < (eu_u32)EU_LANES; ++i) {
        r->rec[h][i][0] = words[i * 3u];
        r->rec[h][i][1] = words[i * 3u + 1u];
        r->rec[h][i][2] = words[i * 3u + 2u];
    }
    r->rec_seq[h] = r->rec_seq[h] + 1u;
}

// ---- The tick's state (section 2): 232 bytes (version 4; 208 in version 3).
struct EuLaneRun {
    eu_u8 pos;        // the step now, 0..31 (may stand at or above a lowered `steps` until the next step)
    eu_u8 sounding;   // the note this lane has on, EU_NONE for none (current host's lanes only)
    eu_s16 left;      // pulses to the next step
    eu_s16 off_left;  // pulses to the end of the sounding note
    eu_u16 pad;
};
enum {
    EU_F_TICKED = 1,    // a tick has come since the start (EuRun was set up)
    EU_F_WAITING = 2,   // the clock waits for pulse 0 (or 2 still ticks) to restart
    EU_F_REALIGN = 4,   // a realign is pending: restart when in_beat next wraps
    EU_F_HAVE0 = 8,     // EU_F_HAVE0 << h: a whole record copy of host h has been taken
    // (version 4) the stop state, each << h but FRESH; no two bits meet (8 and 16 are HAVE0's)
    EU_F_ARMWAIT = 32,      // the clock's wait is host h's armed wait: pulse 0, a missed 0 and still ticks do not end it
    EU_F_STOPPED = 128,     // host h is stopped: its ticks end its notes and make no on
    EU_F_ARMED = 512,       // host h was started by an armed start: D6 watches it
    EU_F_TAPE_SEEN = 2048,  // host h's ticks saw the tape's clock since that start
    EU_F_FRESH = 8192       // the last restart was the tape's own, less than an eighth ago, no start since (R11, R16)
};
struct EuRun {
    // the clock: 12 words
    eu_u32 last_pulse, last_count, last_host, last_ms;
    eu_u32 phase, in_beat;          // 0..191 and 0..95 since the last restart
    eu_u32 epoch_seen[EU_HOSTS], realign_seen, last_clock;
    eu_u32 still;                   // ticks in a row with `pulse` unchanged
    eu_u32 flags;                   // EU_F_*
    // (version 4) the stop state's words, per host
    eu_u32 toggle_seen[EU_HOSTS];   // the clicks taken (EuTickIn.toggle at this host's last tick)
    eu_u32 arm_seen[EU_HOSTS];      // the armed starts seen (EuTickIn.arm)
    eu_u32 arm_left[EU_HOSTS];      // pulses left of the armed count, 0 = none
    EuLaneRun lane[EU_HOSTS][EU_LANES];
    eu_u32 copy[EU_HOSTS][EU_LANES * 3];   // the last whole record copies
};
static_assert(sizeof(EuLaneRun) == 8, "EuLaneRun is 8 bytes");
static_assert(sizeof(EuRun) == 232, "EuRun is 232 bytes (DESIGN.md section 2, version 4)");

// What a tick hands eu_tick. The pack fills it from Op1fTick (host, pulse, count, clock, jumped, us), op1f_ms() and
// single-word reads: epoch[host] and realign_req; (version 4) after the epoch, toggle[host] and arm[host].
struct EuTickIn {
    eu_u32 host, pulse, count, clock, jumped, us, ms, epoch, realign_req;
    eu_u32 toggle, arm;             // (version 4) the clicks and the armed starts asked for this host (counters)
};

// One action: an off (on = 0) or an on, of `note` at `vel`, for `lane` of the host.
struct EuAction { eu_u8 on, note, vel, lane; };
struct EuActions {
    eu_u32 host, epoch;             // the host and epoch[host] the actions were decided under
    eu_u32 n;                       // actions in act[], in the order to do them
    EuAction act[EU_ACTIONS];
    eu_u32 pos_word[EU_HOSTS];      // 4 x 5-bit pos for each host, for the frame
    // what happened this tick, for the pack's counts
    eu_u32 late;                    // lanes that stepped more than once (only the last step played)
    eu_u32 gap;                     // 1: the gap rule ended this host's notes
    eu_u32 rec_refused;             // record copies refused (odd or torn)
    eu_u32 restarted;               // 1: jumped, TAPE turn or a start
    eu_u32 realigned;               // 1: a pending realign landed
    eu_u32 waiting;                 // 1: the clock waits to start
    // (version 4)
    eu_u32 run_word;                // bits 0-1 host stopped (synth, drum); bits 8-15, 16-23 toggle_seen[0], [1] & 0xFF
    eu_u32 clicks;                  // the clicks taken this tick (n)
    eu_u32 armed;                   // 1: an armed start was taken
    eu_u32 back;                    // 1: D6 stopped the host
};

// What eu_perform did. late_end: an on accepted after the epoch moved, ended at once; late_end_refused: that end
// refused because the stop came after the on and the base had already ended it (harmless, not off_refused).
struct EuDone { eu_u32 ons, offs, on_refused, off_refused, late_end, late_end_refused, cut; };

static inline void eu_act(EuActions* a, eu_u32 on, eu_u32 note, eu_u32 vel, eu_u32 lane) {
    if (a->n >= (eu_u32)EU_ACTIONS) return;   // never reached: at most 11
    EuAction* x = &a->act[a->n++];
    x->on = (eu_u8)on; x->note = (eu_u8)note; x->vel = (eu_u8)vel; x->lane = (eu_u8)lane;
}

static inline int eu_len_ok(eu_u32 len) { return len >= 12u && len <= 192u; }

// Pulses from now to the next step of a lane of `len` pulses, on the grid that started at phase 0:
// len - (phase mod len), with phase < 192 and len >= 12: at most 16 subtractions.
static inline eu_s16 eu_left_at(eu_u32 phase, eu_u32 len) {
    eu_u32 r = phase, rounds = 0;
    while (r >= len) { r -= len; ++rounds; }
    EU_LOOP_SEEN(1, rounds);
    (void)rounds;
    return (eu_s16)(len - r);
}

// Take host h's record if it is whole (section 4, sequence word). A lane whose pulses a step changed gets
// left = L - (phase mod L). Answers 1 when a copy was refused.
static inline eu_u32 eu_take(EuRun* r, const EuRecords* rec, eu_u32 h) {
    eu_u32 s1 = rec->rec_seq[h];
    if (s1 == 0) return 0;                      // not published yet: nothing plays
    if (s1 & 1u) return 1;                      // the frame is writing: keep the last copy
    eu_u32 t[EU_LANES * 3];
    for (eu_u32 i = 0; i < (eu_u32)EU_LANES; ++i) {
        t[i * 3u] = rec->rec[h][i][0]; t[i * 3u + 1u] = rec->rec[h][i][1]; t[i * 3u + 2u] = rec->rec[h][i][2];
    }
    if (rec->rec_seq[h] != s1) return 1;        // written meanwhile: torn, retried at the next pulse
    eu_u32 have = r->flags & ((eu_u32)EU_F_HAVE0 << h);
    for (eu_u32 i = 0; i < (eu_u32)EU_LANES; ++i) {
        eu_u32 len = eu_w2_len(t[i * 3u + 2u]), old = have ? eu_w2_len(r->copy[h][i * 3u + 2u]) : 0u;
        if (len != old && eu_len_ok(len)) r->lane[h][i].left = eu_left_at(r->phase, len);
    }
    for (eu_u32 i = 0; i < (eu_u32)(EU_LANES * 3); ++i) r->copy[h][i] = t[i];
    r->flags |= (eu_u32)EU_F_HAVE0 << h;
    return 0;
}

// The clock and every lane on by g pulses (g <= 96); stepped[] counts each lane's steps.
static inline void eu_advance(EuRun* r, eu_u32 g, eu_u8* stepped) {
    r->phase += g;
    if (r->phase >= (eu_u32)EU_PULSE_PHASE) r->phase -= (eu_u32)EU_PULSE_PHASE;
    r->in_beat += g;
    if (r->in_beat >= (eu_u32)EU_PULSE_BEAT) r->in_beat -= (eu_u32)EU_PULSE_BEAT;
    for (eu_u32 h = 0; h < (eu_u32)EU_HOSTS; ++h) {
        if (!(r->flags & ((eu_u32)EU_F_HAVE0 << h))) continue;
        for (eu_u32 i = 0; i < (eu_u32)EU_LANES; ++i) {
            eu_u32 len = eu_w2_len(r->copy[h][i * 3u + 2u]), steps = eu_w1_steps(r->copy[h][i * 3u + 1u]);
            if (!eu_len_ok(len)) continue;
            EuLaneRun* l = &r->lane[h][i];
            int left = l->left - (int)g;
            eu_u32 rounds = 0;
            while (left <= 0) {
                left += (int)len;
                l->pos = (eu_u8)(l->pos + 1u >= steps ? 0u : l->pos + 1u);
                ++rounds;
            }
            EU_LOOP_SEEN(0, rounds);
            l->left = (eu_s16)left;
            stepped[h * EU_LANES + i] = (eu_u8)(stepped[h * EU_LANES + i] + rounds);
        }
    }
}

// A restart: every lane at step 0 (which plays now), phase = in_beat = 0; then on by `extra` pulses, when the
// restart's own moment lies `extra` pulses before this tick (a wrap missed pulse 0, a realign past its beat).
// (version 4) It ends both armed waits and clears FRESH; eu_tick sets FRESH again when the restart is the tape's own.
static inline void eu_restart(EuRun* r, eu_u32 extra, eu_u8* stepped) {
    r->phase = 0; r->in_beat = 0;
    r->flags &= ~((eu_u32)EU_F_WAITING | (eu_u32)EU_F_REALIGN | (eu_u32)EU_F_ARMWAIT | ((eu_u32)EU_F_ARMWAIT << 1) |
                  (eu_u32)EU_F_FRESH);
    for (eu_u32 h = 0; h < (eu_u32)EU_HOSTS; ++h) {
        if (!(r->flags & ((eu_u32)EU_F_HAVE0 << h))) continue;
        for (eu_u32 i = 0; i < (eu_u32)EU_LANES; ++i) {
            eu_u32 len = eu_w2_len(r->copy[h][i * 3u + 2u]);
            EuLaneRun* l = &r->lane[h][i];
            l->pos = 0;
            if (!eu_len_ok(len)) continue;
            l->left = (eu_s16)len;
            stepped[h * EU_LANES + i] = 1;
        }
    }
    if (extra) eu_advance(r, extra, stepped);
}

// Every sounding note of host h ended (into the actions).
static inline void eu_end_all(EuRun* r, eu_u32 h, EuActions* a) {
    for (eu_u32 i = 0; i < (eu_u32)EU_LANES; ++i) {
        EuLaneRun* l = &r->lane[h][i];
        if (l->sounding != EU_NONE) { eu_act(a, 0, l->sounding, 0, i); l->sounding = EU_NONE; }
    }
}

// (version 4) D6's watch of host h, called once, at each tick of h after the clicks and the armed start: an armed
// start seen through a tape take goes back to stopped when the tape stops. Answers 1 when it stopped the host (`back`).
static inline eu_u32 eu_back_to_stopped(EuRun* r, eu_u32 h, eu_u32 clock) {
    eu_u32 armed = (eu_u32)EU_F_ARMED << h, seen = (eu_u32)EU_F_TAPE_SEEN << h;
    // R18: the tape's clock seen at any tick (of either host) marks TAPE_SEEN (= ARMED << 2) for every host whose
    // ARMED is set, so an instrument change inside the eighth after the armed key keeps D6; the stop still comes at
    // h's own tick
    if (clock == (eu_u32)EU_CLOCK_TAPE) {
        r->flags |= (r->flags & ((eu_u32)EU_F_ARMED | ((eu_u32)EU_F_ARMED << 1))) << 2;
        return 0;
    }
    if (!(r->flags & armed)) return 0;
    if (!(r->flags & seen)) return 0;
    r->flags = (r->flags & ~(armed | seen)) | ((eu_u32)EU_F_STOPPED << h);
    r->arm_left[h] = 0;
    return 1;
}

// (version 4) Host x's armed count, one straight block a host: `gone` pulses off a count that is not 0 and was not
// set in this tick. At its end: answers 1 when x's armed wait was still on (the clock restarts), and the start becomes
// a plain one (ARMED cleared) unless the tape's clock was seen since it (R2, R12, R13).
static inline eu_u32 eu_arm_count(EuRun* r, eu_u32 x, eu_u32 gone, eu_u32 set) {
    if (!r->arm_left[x] || set) return 0;
    if (r->arm_left[x] > gone) { r->arm_left[x] -= gone; return 0; }
    r->arm_left[x] = 0;
    if (!(r->flags & ((eu_u32)EU_F_TAPE_SEEN << x))) r->flags &= ~((eu_u32)EU_F_ARMED << x);
    return (r->flags & ((eu_u32)EU_F_ARMWAIT << x)) ? 1u : 0u;
}

// A tick (section 3 step clock, section 4 steps 1, 2 and 6; version 4's steps 1a, 1b and 2). Fills `a`; calls nothing.
static inline void eu_tick(EuRun* r, const EuRecords* rec, const EuTickIn* in, EuActions* a) {
    eu_u32 h = in->host;
    a->host = h; a->epoch = in->epoch; a->n = 0;
    a->late = 0; a->gap = 0; a->rec_refused = 0; a->restarted = 0; a->realigned = 0; a->waiting = 0;
    a->pos_word[0] = 0; a->pos_word[1] = 0;
    a->run_word = 0; a->clicks = 0; a->armed = 0; a->back = 0;
    if (h >= (eu_u32)EU_HOSTS) return;
    eu_u32 pulse = in->pulse > 47u ? 47u : in->pulse;
    eu_u32 ticked = r->flags & (eu_u32)EU_F_TICKED;
    if (!ticked) {                                       // from all zero: set up (version 4: the stop state stays 0)
        for (eu_u32 hh = 0; hh < (eu_u32)EU_HOSTS; ++hh)
            for (eu_u32 i = 0; i < (eu_u32)EU_LANES; ++i) {
                EuLaneRun* l = &r->lane[hh][i];
                l->pos = 0; l->sounding = EU_NONE; l->left = 0; l->off_left = 0; l->pad = 0;
            }
        r->phase = 0; r->in_beat = 0; r->still = 0;
        r->realign_seen = in->realign_req;               // a press before the first tick: the start restarts anyway
        r->flags &= ~((eu_u32)EU_F_WAITING | (eu_u32)EU_F_REALIGN);
    }
    int start = !ticked;
    // 1. epoch: a stop of this host (only a STOP moves it, version 3); the base has ended its notes
    if (in->epoch != r->epoch_seen[h]) {
        r->epoch_seen[h] = in->epoch;
        for (eu_u32 i = 0; i < (eu_u32)EU_LANES; ++i) r->lane[h][i].sounding = EU_NONE;
        if (ticked && r->last_host == h) start = 1;      // from the other host without a gap: continuous
    }
    for (eu_u32 hh = 0; hh < (eu_u32)EU_HOSTS; ++hh) a->rec_refused += eu_take(r, rec, hh);
    if (in->realign_req != r->realign_seen) { r->realign_seen = in->realign_req; r->flags |= (eu_u32)EU_F_REALIGN; }
    // 1a. (version 4) the clicks of h, then the armed start of h (section 3, "stop and start"); `go` says which start
    // they ask: NOW (a click's start on the own clock), WAIT (a click's start on another clock), ARM (an armed start)
    enum { GO_NONE = 0, GO_NOW = 1, GO_WAIT = 2, GO_ARM = 3 };
    eu_u32 go = GO_NONE, arm_set = 0;
    eu_u32 stop_bit = (eu_u32)EU_F_STOPPED << h;
    eu_u32 n = in->toggle - r->toggle_seen[h];
    r->toggle_seen[h] = in->toggle;
    a->clicks = n;
    if (n & 1u) {                                        // an odd number flips; an even one changes nothing
        r->flags ^= stop_bit;
        r->flags &= ~(((eu_u32)EU_F_ARMED | (eu_u32)EU_F_TAPE_SEEN | (eu_u32)EU_F_ARMWAIT) << h);
        r->arm_left[h] = 0;
        if (!(r->flags & stop_bit)) go = in->clock == (eu_u32)EU_CLOCK_OWN ? GO_NOW : GO_WAIT;
    }
    if (in->arm != r->arm_seen[h]) {
        r->arm_seen[h] = in->arm;
        if (r->flags & stop_bit) {                       // (a playing host: the difference taken, nothing more)
            r->flags = (r->flags & ~(stop_bit | ((eu_u32)EU_F_TAPE_SEEN << h))) | ((eu_u32)EU_F_ARMED << h);
            r->arm_left[h] = (eu_u32)EU_ARM_WAIT;
            arm_set = 1u << h;
            go = GO_ARM;
            a->armed = 1;
        }
    }
    // 1b. (version 4) D6, the one call; then the stop state, read once for the rest of the tick
#if EU_BACK_TO_STOPPED
    a->back = eu_back_to_stopped(r, h, in->clock);
#endif
    eu_u32 stopped = r->flags & stop_bit;
    // 2. gap: more than 100 ms and more than an eighth's time since the last tick
    eu_u32 gap_now = 0;
    if (ticked) {
        eu_u32 gap = in->ms - r->last_ms, us = in->us;
        if (gap > 1000000u) gap = 1000000u;
        if (us > 20000000u) us = 20000000u;
        if (gap > (eu_u32)EU_GAP_MS && gap * 1000u > 48u * us) gap_now = 1;
    }
    if (gap_now || stopped) eu_end_all(r, h, a);         // (version 4) the gap's and the stop's one call
    if (gap_now) { a->gap = 1; start = 1; }
    // gone
    eu_u32 gone = 1, wrapped = 0;
    if (ticked && pulse != r->last_pulse) {
        if (pulse > r->last_pulse) gone = pulse - r->last_pulse;
        else { gone = pulse + 48u - r->last_pulse; wrapped = 1; }
        r->still = 0;
    } else {
        if (ticked) { if (r->still < 255u) ++r->still; }
        eu_u32 d = in->count - r->last_count;
        if (ticked && r->last_host == h && d >= 1u && d < 0x80000000u) gone = d > 96u ? 96u : d;
    }
    // the starts: a start this tick (first tick, STOP, gap) wins and ends an armed wait for good (version 4)
    eu_u32 now = 0, grid = 0;
    if (start) {
        r->flags = (r->flags | (eu_u32)EU_F_WAITING) & ~((eu_u32)EU_F_ARMWAIT | ((eu_u32)EU_F_ARMWAIT << 1));
        r->flags &= ~(eu_u32)EU_F_FRESH;                 // R16: the plain wait moves no grid, so no rule (2) after it
        r->still = 0;
    } else if (go == GO_WAIT) {
        r->flags |= (eu_u32)EU_F_WAITING; r->still = 0;
    } else if (go == GO_ARM) {
        if (in->clock == (eu_u32)EU_CLOCK_TAPE && (r->flags & (eu_u32)EU_F_FRESH) && r->phase + gone < (eu_u32)EU_PULSE_EIGHTH)
            grid = r->phase + gone;                      // rule (2): on the take's grid (R11)
        else if (in->clock == (eu_u32)EU_CLOCK_OWN) {    // rule (3): the armed wait
            r->flags |= (eu_u32)EU_F_WAITING | ((eu_u32)EU_F_ARMWAIT << h); r->still = 0;
        } else {                                         // rule (4): D3's rule
            r->flags |= (eu_u32)EU_F_WAITING; r->still = 0;
        }
    } else if (go == GO_NOW) now = 1;
    // (version 4) the armed counts, one block a host
    eu_u32 out = eu_arm_count(r, 0, gone, arm_set & 1u);
    out |= eu_arm_count(r, 1, gone, arm_set & 2u);
    // the ends of gates (offs first)
    for (eu_u32 i = 0; i < (eu_u32)EU_LANES; ++i) {
        EuLaneRun* l = &r->lane[h][i];
        if (l->sounding == EU_NONE) continue;
        int left = l->off_left - (int)gone;
        if (left <= 0) { eu_act(a, 0, l->sounding, 0, i); l->sounding = EU_NONE; left = 0; }
        l->off_left = (eu_s16)left;
    }
    // the clock
    eu_u8 stepped[EU_HOSTS * EU_LANES];
    for (eu_u32 i = 0; i < (eu_u32)(EU_HOSTS * EU_LANES); ++i) stepped[i] = 0;
    int tape = in->jumped != 0u || (ticked && in->clock == (eu_u32)EU_CLOCK_TAPE && r->last_clock != (eu_u32)EU_CLOCK_TAPE);
    int restart = tape || now || grid || out;
    eu_u32 extra = grid && !tape ? grid : 0u;
    eu_u32 armwait = r->flags & ((eu_u32)EU_F_ARMWAIT | ((eu_u32)EU_F_ARMWAIT << 1));
    if (!restart && (r->flags & (eu_u32)EU_F_WAITING) && !armwait) {   // an armed wait: waiting only
        if (pulse == 0) restart = 1;
        else if (!start && wrapped) { restart = 1; extra = pulse; }   // pulse 0 was missed: the grid from it
        else if (!start && r->still >= 2u) restart = 1;
    }
    if (restart) {
        eu_u32 fresh = r->flags & (eu_u32)EU_F_FRESH;
        eu_restart(r, extra, stepped);
        if (tape) r->flags |= (eu_u32)EU_F_FRESH;          // the tape's own restart
        else if (grid) r->flags |= fresh;                  // rule (2) keeps it
        a->restarted = 1;
    } else if (r->flags & (eu_u32)EU_F_WAITING) {
        a->waiting = 1;
    } else if ((r->flags & (eu_u32)EU_F_REALIGN) && r->in_beat + gone >= (eu_u32)EU_PULSE_BEAT) {
        eu_restart(r, r->in_beat + gone - (eu_u32)EU_PULSE_BEAT, stepped);
        a->realigned = 1;
    } else {
        eu_advance(r, gone, stepped);
    }
    if (r->phase >= (eu_u32)EU_PULSE_EIGHTH) r->flags &= ~(eu_u32)EU_F_FRESH;
    for (eu_u32 i = 0; i < (eu_u32)(EU_HOSTS * EU_LANES); ++i) if (stepped[i] > 1u) ++a->late;
    // this host's ons: the lane's own note ended first, and the same note held by another lane; (version 4) none for
    // a stopped host
    for (eu_u32 i = 0; i < (eu_u32)EU_LANES && !stopped; ++i) {
        if (!stepped[h * EU_LANES + i] || !(r->flags & ((eu_u32)EU_F_HAVE0 << h))) continue;
        EuLaneRun* l = &r->lane[h][i];
        eu_u32 w0 = r->copy[h][i * 3u], w1 = r->copy[h][i * 3u + 1u], w2 = r->copy[h][i * 3u + 2u];
        eu_u32 pos = l->pos;
        if (pos >= eu_w1_steps(w1) || !((w0 >> pos) & 1u) || eu_w1_muted(w1)) continue;
        eu_u32 note = eu_w1_note(w1);
        eu_u32 vel = pos == eu_w1_one_step(w1) ? eu_w2_v_one(w2) : eu_w2_v_other(w2);
        eu_u32 gate = eu_w2_gate(w2);
        if (vel < 1u) vel = 1u;
        if (gate < 1u) gate = 1u;
        if (l->sounding != EU_NONE) { eu_act(a, 0, l->sounding, 0, i); l->sounding = EU_NONE; }
        for (eu_u32 j = 0; j < (eu_u32)EU_LANES; ++j) {
            EuLaneRun* o = &r->lane[h][j];
            if (o->sounding == note) { eu_act(a, 0, note, 0, j); o->sounding = EU_NONE; }
        }
        eu_act(a, 1, note, vel, i);
        l->sounding = (eu_u8)note;
        l->off_left = (eu_s16)gate;
    }
    // 6. the positions
    for (eu_u32 hh = 0; hh < (eu_u32)EU_HOSTS; ++hh) {
        eu_u32 w = 0;
        for (eu_u32 i = 0; i < (eu_u32)EU_LANES; ++i) w |= ((eu_u32)r->lane[hh][i].pos & 31u) << (i * 5u);
        a->pos_word[hh] = w;
    }
    a->run_word = ((r->flags >> 7) & 3u) | (r->toggle_seen[0] & 0xFFu) << 8 | (r->toggle_seen[1] & 0xFFu) << 16;
    r->last_pulse = pulse; r->last_count = in->count; r->last_host = h; r->last_ms = in->ms;
    r->last_clock = in->clock;
    r->flags |= (eu_u32)EU_F_TICKED;
}

// Section 4 steps 3 to 5: the actions done in order with the pack's calls. C has
//   int on(unsigned note, unsigned vel)   op1f_note_on(CARD, note, vel, 0)
//   int off(unsigned note)                op1f_note_off(CARD, note, 0)
//   unsigned epoch()                      a single-word read of epoch[host]
// Before each call, and after each accepted on, epoch[host] is read again: if it moved (a stop came between the
// decision and the call; the base has ended the notes), an accepted on is ended at once and nothing more is done.
// That end is refused when the stop came after the on (the base ended it too); either way nothing is left on.
// The next tick forgets the host's notes. A refused on leaves its lane silent, so no off is made for it.
// Not inside op1f_mask. At most 11 calls from the list, plus 1 end after an epoch change.
template <class C>
static inline void eu_perform(EuRun* r, const EuActions* a, C& c, EuDone* d) {
    d->ons = 0; d->offs = 0; d->on_refused = 0; d->off_refused = 0; d->late_end = 0; d->late_end_refused = 0; d->cut = 0;
    if (a->host >= (eu_u32)EU_HOSTS) return;
    eu_u32 dead[EU_LANES], dn = 0;               // notes whose on was refused this tick: a later retrigger end is skipped
    for (eu_u32 i = 0; i < a->n; ++i) {
        const EuAction* x = &a->act[i];
        if (c.epoch() != a->epoch) { d->cut = 1; return; }
        eu_u32 k = 0;
        while (k < dn && dead[k] != x->note) ++k;
        if (k < dn) { dead[k] = dead[--dn]; if (!x->on) continue; }
        if (!x->on) {
            if (c.off(x->note)) ++d->offs; else ++d->off_refused;
            continue;
        }
        if (!c.on(x->note, x->vel)) {
            ++d->on_refused;
            EuLaneRun* l = &r->lane[a->host][x->lane & 3u];
            if (l->sounding == x->note) l->sounding = EU_NONE;
            if (dn < (eu_u32)EU_LANES) dead[dn++] = x->note;
            continue;
        }
        ++d->ons;
        if (c.epoch() != a->epoch) {
            ++d->late_end;
            if (!c.off(x->note)) ++d->late_end_refused;
            d->cut = 1;
            return;
        }
    }
}

#endif
