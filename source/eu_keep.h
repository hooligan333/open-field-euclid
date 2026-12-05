// euclid: the keep and the texts (DESIGN.md sections 5, 6 and 9). The writer of the kept form `euclid_lanes`, its
// tolerant reader, the rule of when the frame reads and sets the value, and the page's texts (note names, numbers,
// rates, gates, the clock) without division. The same code on the computer and on the unit: no includes, no library
// call, no division or modulo, no float, no 64-bit type, no heap, no constructor, no struct copy, no recursion.
// Calls nothing: the pack makes the op1f_value_get / op1f_value_set calls and the log lines (section 9) as told here.
//
// How the pack drives the keep, all from the frame function (L7:98):
//   when `changed` told LOADED or MADE for the tape:     eu_keep_told(&keep, how)
//   when the owner edits a lane (any kept value):        eu_keep_edited(&keep)
//   once a frame:   switch (eu_keep_next(&keep, lane, text, room)) {
//     case EU_KEEP_GET: got = op1f_value_get(CARD, OP1F_KEEP_TAPE, 0, "euclid_lanes", text, room);
//                       say = eu_keep_got(&keep, got, text, lane);  // lane[][] now holds what was taken
//                       if (say.applied) reset pat/own and publish both records;  log as `say` tells
//     case EU_KEEP_SET: answer = op1f_value_set(CARD, OP1F_KEEP_TAPE, 0, "euclid_lanes", text);
//                       say = eu_keep_was_set(&keep, answer, text); log as `say` tells }
// An EuKeep of zeroes is the start: the first frame tries one read.
#ifndef EU_KEEP_H
#define EU_KEEP_H

#ifndef EU_TYPES_DEFINED
#define EU_TYPES_DEFINED
typedef unsigned int eu_u32;
typedef unsigned char eu_u8;
#endif

// The edit lane (DESIGN.md section 2): 8 bytes of u8. flags: bits 0-1 gate quarters - 1, bit 2 muted. The struct is
// eu_player.h's too (the same 8 fields, one guard); the flag names are this header's own, outside it, so the core's
// headers compile together in either order (core/euclid_core.h; core/test/test_headers.cpp).
#ifndef EU_LANE_DEFINED
#define EU_LANE_DEFINED
struct EuLane { eu_u8 steps, hits, rot, rate, note, vel, accent, flags; };
#endif
enum { EU_FLAG_GATE = 3, EU_FLAG_MUTED = 4 };

// The rates' pulses a step, by rate index (as EU_RATE_PULSES in eu_rule.h; kept here so this header stands alone).
static const eu_u8 EU_KEEP_PULSES[8] = { 192, 96, 64, 48, 32, 24, 16, 12 };

// The base's answers and `changed`'s `how` this needs (H:400, H:845-846). The pack holds these to the header's own.
enum { EU_ANS_NO_FILE = -1, EU_ANS_TOO_LARGE = -2, EU_ANS_NOT_NOW = -3 };
enum { EU_TOLD_LOADED = 1, EU_TOLD_MADE = 6 };

// EU_KEEP_MOST: the longest text the writer makes (section 5: 264 bytes). EU_KEEP_ROOM: the frame's text room.
// EU_KEEP_STAND: frames an edit stands before the value is set. EU_KEEP_FORM_SAID: form lines a start (section 9).
enum { EU_KEEP_MOST = 264, EU_KEEP_ROOM = 768, EU_KEEP_STAND = 30, EU_KEEP_FORM_SAID = 4, EU_KEEP_HELD = 272 };

// ---- defaults (section 2), both hosts alike but for the notes. Host 0 the synth, 1 the drum (H:604).
static inline void eu_keep_default_lane(EuLane* l, eu_u32 host, eu_u32 i) {
    static const eu_u8 D[4][7] = {          // steps, hits, rot, rate index, vel, accent, flags (gate 1/2: 2 quarters)
        { 8, 3, 0, 5, 111, 2, 1 }, { 8, 2, 2, 3, 103, 0, 1 }, { 16, 7, 0, 5, 79, 3, 1 }, { 9, 4, 0, 5, 95, 2, 1 } };
    static const eu_u8 NOTE[2][4] = { { 48, 55, 60, 67 }, { 53, 55, 57, 60 } };
    i &= 3u; host &= 1u;
    l->steps = D[i][0]; l->hits = D[i][1]; l->rot = D[i][2]; l->rate = D[i][3];
    l->note = NOTE[host][i]; l->vel = D[i][4]; l->accent = D[i][5]; l->flags = D[i][6];
}
static inline void eu_keep_defaults(EuLane* four, eu_u32 host) {
    for (eu_u32 i = 0; i < 4u; ++i) eu_keep_default_lane(&four[i], host, i);
}
static inline void eu_lane_copy(EuLane* to, const EuLane* from) {
    to->steps = from->steps; to->hits = from->hits; to->rot = from->rot; to->rate = from->rate;
    to->note = from->note; to->vel = from->vel; to->accent = from->accent; to->flags = from->flags;
}

// ---- writing texts. Each put writes before `stop` and answers the next place; the caller ends the text.
static inline char* eu_put(char* p, char* stop, const char* s) {
    while (*s && p < stop) *p++ = *s++;
    return p;
}
static inline char* eu_put_char(char* p, char* stop, char c) {
    if (p < stop) *p++ = c;
    return p;
}
// The decimal digits of v into d[0..9], most significant first, by taking powers of ten off (no division).
static inline void eu_digits(eu_u32 v, eu_u8* d) {
    static const eu_u32 TENS[10] = { 1000000000u, 100000000u, 10000000u, 1000000u, 100000u, 10000u, 1000u, 100u, 10u, 1u };
    for (eu_u32 i = 0; i < 10u; ++i) {
        eu_u8 digit = 0;
        while (v >= TENS[i]) { v -= TENS[i]; ++digit; }
        d[i] = digit;
    }
}
static inline char* eu_put_number(char* p, char* stop, eu_u32 v) {
    eu_u8 d[10];
    eu_digits(v, d);
    eu_u32 i = 0;
    while (i < 9u && d[i] == 0) ++i;
    for (; i < 10u; ++i) p = eu_put_char(p, stop, (char)('0' + d[i]));
    return p;
}
// v in hundredths as whole.hh: 20525 is "205.25", 9850 is "98.50", 5 is "0.05".
static inline char* eu_put_hundredths(char* p, char* stop, eu_u32 v) {
    eu_u8 d[10];
    eu_digits(v, d);
    eu_u32 i = 0;
    while (i < 7u && d[i] == 0) ++i;
    for (; i < 8u; ++i) p = eu_put_char(p, stop, (char)('0' + d[i]));
    p = eu_put_char(p, stop, '.');
    p = eu_put_char(p, stop, (char)('0' + d[8]));
    return eu_put_char(p, stop, (char)('0' + d[9]));
}
// End a text begun at `out` (room >= 1) at p, and answer its length.
static inline eu_u32 eu_end(char* out, char* p) {
    *p = 0;
    eu_u32 n = 0;
    while (out + n < p) ++n;
    return n;
}

// ---- the page's texts (sections 1 and 6). Each writes a text ended with a zero into out (room >= 1, cut to fit)
// and answers its length.
static inline eu_u32 eu_text_number(char* out, eu_u32 room, eu_u32 v) {
    return eu_end(out, eu_put_number(out, out + room - 1, v));
}
// A note as the page shows it: synth `C#4` (MIDI 60 = C4, sharps, 0 is `C-1`); drum `PAD n` (n = note - 52) for
// 53..76, otherwise `N 40`.
static inline char* eu_put_note(char* p, char* stop, eu_u32 host, eu_u32 note) {
    if (host & 1u) {
        if (note >= 53u && note <= 76u) { p = eu_put(p, stop, "PAD "); return eu_put_number(p, stop, note - 52u); }
        p = eu_put(p, stop, "N ");
        return eu_put_number(p, stop, note);
    }
    static const char NAME[12][3] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    eu_u32 octave = 0;                          // octaves above C-1, by subtraction: at most 21 for a u8
    note &= 0xFFu;
    while (note >= 12u) { note -= 12u; ++octave; }
    p = eu_put(p, stop, NAME[note]);
    if (octave == 0) return eu_put(p, stop, "-1");
    return eu_put_number(p, stop, octave - 1u);
}
static inline eu_u32 eu_text_note(char* out, eu_u32 room, eu_u32 host, eu_u32 note) {
    return eu_end(out, eu_put_note(out, out + room - 1, host, note));
}
static const char EU_RATE_NAME[8][6] = { "1/2", "1/4", "1/4T", "1/8", "1/8T", "1/16", "1/16T", "1/32" };
static const char EU_GATE_NAME[4][5] = { "1/4", "1/2", "3/4", "FULL" };
static inline eu_u32 eu_text_rate(char* out, eu_u32 room, eu_u32 rate) {
    return eu_end(out, eu_put(out, out + room - 1, EU_RATE_NAME[rate & 7u]));
}
// quarters 1..4 (flags bits 0-1 plus one).
static inline eu_u32 eu_text_gate(char* out, eu_u32 room, eu_u32 quarters) {
    return eu_end(out, eu_put(out, out + room - 1, EU_GATE_NAME[(quarters - 1u) & 3u]));
}
// The clock: `TAPE 205.25`, `OWN 100.00`, `MIDI 98.50` (clock as OP1F_CLOCK_OWN 0, TAPE 1, MIDI 2; tempo in
// hundredths, H:608).
static inline eu_u32 eu_text_clock(char* out, eu_u32 room, eu_u32 clock, eu_u32 tempo) {
    char* stop = out + room - 1;
    char* p = eu_put(out, stop, clock == 1u ? "TAPE " : clock == 2u ? "MIDI " : "OWN ");
    return eu_end(out, eu_put_hundredths(p, stop, tempo));
}
// Hint texts: `LANE 2: C#4` after an assignment (lane 1..4), `FOR LANE 4` while a T key is held.
static inline eu_u32 eu_text_lane_note(char* out, eu_u32 room, eu_u32 lane, eu_u32 host, eu_u32 note) {
    char* stop = out + room - 1;
    char* p = eu_put(out, stop, "LANE ");
    p = eu_put_number(p, stop, lane);
    p = eu_put(p, stop, ": ");
    return eu_end(out, eu_put_note(p, stop, host, note));
}
static inline eu_u32 eu_text_for_lane(char* out, eu_u32 room, eu_u32 lane) {
    char* stop = out + room - 1;
    return eu_end(out, eu_put_number(eu_put(out, stop, "FOR LANE "), stop, lane));
}

// ---- the writer (section 5). Members in name order:
// {"drum":[[steps,hits,rot,pulses,note,vel,accent,gate,muted],...4],"synth":[...4],"version":1}
// Answers the length, or 0 when room is too small for the whole text (nothing usable then).
static inline char* eu_put_host(char* p, char* stop, const EuLane* four) {
    p = eu_put_char(p, stop, '[');
    for (eu_u32 i = 0; i < 4u; ++i) {
        const EuLane* l = &four[i];
        p = eu_put(p, stop, i ? ",[" : "[");
        p = eu_put_number(p, stop, l->steps);                     p = eu_put_char(p, stop, ',');
        p = eu_put_number(p, stop, l->hits);                      p = eu_put_char(p, stop, ',');
        p = eu_put_number(p, stop, l->rot);                       p = eu_put_char(p, stop, ',');
        p = eu_put_number(p, stop, EU_KEEP_PULSES[l->rate & 7u]); p = eu_put_char(p, stop, ',');
        p = eu_put_number(p, stop, l->note);                      p = eu_put_char(p, stop, ',');
        p = eu_put_number(p, stop, l->vel);                       p = eu_put_char(p, stop, ',');
        p = eu_put_number(p, stop, l->accent);                    p = eu_put_char(p, stop, ',');
        p = eu_put_number(p, stop, (l->flags & EU_FLAG_GATE) + 1u); p = eu_put_char(p, stop, ',');
        p = eu_put_number(p, stop, (l->flags & EU_FLAG_MUTED) ? 1u : 0u);
        p = eu_put_char(p, stop, ']');
    }
    return eu_put_char(p, stop, ']');
}
static inline eu_u32 eu_keep_write(char* out, eu_u32 room, const EuLane (*lane)[4]) {
    if (room < 2u) { if (room) *out = 0; return 0; }
    char* stop = out + room;                     // the text may take room - 1 bytes and its end
    char* p = eu_put(out, stop, "{\"drum\":");
    p = eu_put_host(p, stop, lane[1]);
    p = eu_put(p, stop, ",\"synth\":");
    p = eu_put_host(p, stop, lane[0]);
    p = eu_put(p, stop, ",\"version\":1}");
    if (p >= stop) { *out = 0; return 0; }       // no room for the end, or cut: refuse rather than set a broken text
    return eu_end(out, p);
}

// ---- the tolerant reader. Takes any JSON spacing, members in any order, members it does not know (skipped), and
// takes a host's set only whole: an array of 4 arrays of 9 whole numbers in range (section 5). The base gives JSON
// nested at most 4 deep (L7:56); the skipper counts brackets without recursion.
struct EuJson { const char* p; const char* end; };
static inline eu_u32 eu_j_more(const EuJson* j) { return j->p < j->end && *j->p != 0; }
static inline void eu_j_space(EuJson* j) {
    while (eu_j_more(j) && (*j->p == ' ' || *j->p == '\t' || *j->p == '\n' || *j->p == '\r')) ++j->p;
}
static inline eu_u32 eu_j_eat(EuJson* j, char c) {
    eu_j_space(j);
    if (eu_j_more(j) && *j->p == c) { ++j->p; return 1; }
    return 0;
}
// A whole number of 1 to 9 digits with an optional minus; not one followed by a fraction or an exponent.
static inline eu_u32 eu_j_int(EuJson* j, int* out) {
    eu_j_space(j);
    const char* p = j->p;
    int minus = 0, v = 0, digits = 0;
    if (p < j->end && *p == '-') { minus = 1; ++p; }
    while (p < j->end && *p >= '0' && *p <= '9') {
        if (++digits > 9) return 0;
        v = v * 10 + (*p - '0');
        ++p;
    }
    if (!digits) return 0;
    if (p < j->end && (*p == '.' || *p == 'e' || *p == 'E')) return 0;
    j->p = p;
    *out = minus ? -v : v;
    return 1;
}
// A string; its text (escapes kept as they stand) goes into name (room bytes, ended) when it fits, else name is "".
static inline eu_u32 eu_j_string(EuJson* j, char* name, eu_u32 room) {
    eu_j_space(j);
    if (!eu_j_more(j) || *j->p != '"') return 0;
    ++j->p;
    eu_u32 n = 0, cut = 0;
    while (eu_j_more(j) && *j->p != '"') {
        char c = *j->p++;
        if (c == '\\') {
            if (!eu_j_more(j)) return 0;
            if (n + 1u < room) name[n++] = c; else cut = 1;
            c = *j->p++;
        }
        if (n + 1u < room) name[n++] = c; else cut = 1;
    }
    if (!eu_j_more(j)) return 0;
    ++j->p;
    if (room) name[cut ? 0 : n] = 0;
    return 1;
}
static inline eu_u32 eu_j_word(EuJson* j, const char* w) {
    const char* p = j->p;
    while (*w) { if (p >= j->end || *p != *w) return 0; ++p; ++w; }
    j->p = p;
    return 1;
}
// Skips one value of any kind. Brackets are counted on a stack of 16 bits (deeper than the base ever gives).
static inline eu_u32 eu_j_skip(EuJson* j) {
    char nest[16];
    eu_u32 depth = 0;
    for (;;) {
        eu_j_space(j);
        if (!eu_j_more(j)) return 0;
        char c = *j->p;
        if (c == '{' || c == '[') {
            if (depth >= 16u) return 0;
            nest[depth++] = c == '{' ? '}' : ']';
            ++j->p;
            if (eu_j_eat(j, nest[depth - 1])) { --depth; goto after; }
            if (c == '{') { char k[1]; if (!eu_j_string(j, k, 1) || !eu_j_eat(j, ':')) return 0; }
            continue;                                      // the first element (or member's value) next
        }
        if (c == '"') { char k[1]; if (!eu_j_string(j, k, 1)) return 0; }
        else if (c == 't') { if (!eu_j_word(j, "true")) return 0; }
        else if (c == 'f') { if (!eu_j_word(j, "false")) return 0; }
        else if (c == 'n') { if (!eu_j_word(j, "null")) return 0; }
        else if (c == '-' || (c >= '0' && c <= '9')) {
            const char* p = j->p + 1;
            while (p < j->end && ((*p >= '0' && *p <= '9') || *p == '.' || *p == 'e' || *p == 'E' || *p == '+' || *p == '-')) ++p;
            j->p = p;
        } else return 0;
    after:
        while (depth) {                                    // after a value: the next element, or the end of a nest
            char close = nest[depth - 1];
            if (eu_j_eat(j, ',')) {
                if (close == '}') { char k[1]; if (!eu_j_string(j, k, 1) || !eu_j_eat(j, ':')) return 0; }
                break;
            }
            if (!eu_j_eat(j, close)) return 0;
            --depth;
        }
        if (!depth) return 1;
    }
}
// One lane: [steps, hits, rot, pulses, note, vel, accent, gate, muted], each in range, into l.
static inline eu_u32 eu_j_lane(EuJson* j, EuLane* l) {
    int v[9];
    if (!eu_j_eat(j, '[')) return 0;
    for (eu_u32 i = 0; i < 9u; ++i) {
        if (i && !eu_j_eat(j, ',')) return 0;
        if (!eu_j_int(j, &v[i])) return 0;
    }
    if (!eu_j_eat(j, ']')) return 0;
    if (v[0] < 1 || v[0] > 32 || v[1] < 0 || v[1] > v[0] || v[2] < 0 || v[2] >= v[0]) return 0;
    int rate = -1;
    for (int r = 0; r < 8; ++r) if (v[3] == (int)EU_KEEP_PULSES[r]) rate = r;
    if (rate < 0) return 0;
    if (v[4] < 0 || v[4] > 127 || v[5] < 7 || v[5] > 127 || (v[5] & 7) != 7) return 0;
    if (v[6] < 0 || v[6] > 7 || v[7] < 1 || v[7] > 4 || v[8] < 0 || v[8] > 1) return 0;
    l->steps = (eu_u8)v[0]; l->hits = (eu_u8)v[1]; l->rot = (eu_u8)v[2]; l->rate = (eu_u8)rate;
    l->note = (eu_u8)v[4]; l->vel = (eu_u8)v[5]; l->accent = (eu_u8)v[6];
    l->flags = (eu_u8)((v[7] - 1) | (v[8] ? EU_FLAG_MUTED : 0));
    return 1;
}
static inline eu_u32 eu_j_host(EuJson* j, EuLane* four) {
    if (!eu_j_eat(j, '[')) return 0;
    for (eu_u32 i = 0; i < 4u; ++i) {
        if (i && !eu_j_eat(j, ',')) return 0;
        if (!eu_j_lane(j, &four[i])) return 0;
    }
    return eu_j_eat(j, ']');
}
static inline eu_u32 eu_j_same(const char* a, const char* b) {
    while (*a && *a == *b) { ++a; ++b; }
    return *a == *b;
}

// What a read found: whole (the text is a JSON object, its `version` is 1), and host_ok (bit h: host h's set was
// there and taken whole into lane[h]). lane[h] is written only for a host that is taken.
struct EuKeepForm { eu_u32 whole, host_ok; };
static inline EuKeepForm eu_keep_read(const char* text, eu_u32 length, EuLane (*lane)[4]) {
    EuKeepForm f; f.whole = 0; f.host_ok = 0;
    EuLane got[2][4];
    eu_u32 seen = 0, ok = 0;
    int version = -1;
    EuJson j; j.p = text; j.end = text + length;
    if (!eu_j_eat(&j, '{')) return f;
    if (!eu_j_eat(&j, '}')) {
        for (;;) {
            char name[12];
            if (!eu_j_string(&j, name, sizeof name) || !eu_j_eat(&j, ':')) return f;
            eu_u32 h = eu_j_same(name, "synth") ? 0u : eu_j_same(name, "drum") ? 1u : 2u;
            if (h < 2u || eu_j_same(name, "version")) {
                if (seen & (1u << h)) return f;            // a member twice: not this form
                seen |= 1u << h;
            }
            const char* start = j.p;
            if (h < 2u) {
                if (eu_j_host(&j, got[h])) ok |= 1u << h;
                else { j.p = start; if (!eu_j_skip(&j)) return f; }
            } else if (eu_j_same(name, "version")) {
                int v;
                if (eu_j_int(&j, &v)) version = v;
                else { j.p = start; if (!eu_j_skip(&j)) return f; }
            } else if (!eu_j_skip(&j)) return f;
            if (eu_j_eat(&j, ',')) continue;
            if (eu_j_eat(&j, '}')) break;
            return f;
        }
    }
    eu_j_space(&j);
    if (eu_j_more(&j) || version != 1) return f;
    f.whole = 1;
    f.host_ok = ok;
    for (eu_u32 h = 0; h < 2u; ++h)
        if (ok & (1u << h))
            for (eu_u32 i = 0; i < 4u; ++i) eu_lane_copy(&lane[h][i], &got[h][i]);
    return f;
}

// ---- the rule of the keep (section 5).
//   off         the base does not keep the value (an answer other than NOT_NOW, NO_FILE, TOO_LARGE): no more calls
//   load_waits  a load told (LOADED or MADE) waits to be read
//   first_done  the first frame's one read is done
//   write_back  set the value once, as it is, after a told load taken whole for both hosts, or NO_FILE
//   edit, stand an edit waits to have stood EU_KEEP_STAND frames; the value is then set if its text changed
//   held        the text the tape holds as far as the pack knows (what it set, or a read taken whole), held_len 0: none
//   said_*      log lines said this start, for the caps of section 9
struct EuKeep {
    eu_u32 off, load_waits, first_done, write_back, edit, stand;
    eu_u32 said_form, said_full, said_off;
    eu_u32 held_len;
    char held[EU_KEEP_HELD];
};
// What to log (section 9), at most one kind a call. what:
//   EU_SAY_FORM  "the tape's euclid_lanes is not this form (answer n, host h): defaults, not written back", one line
//                for each bit h of hosts (0 synth, 1 drum, 2 the whole value: no JSON object, or another version);
//                capped at EU_KEEP_FORM_SAID lines a start here
//   EU_SAY_FULL  "the tape's values are full (answer n): ...", once a start
//   EU_SAY_OFF   "the base does not keep euclid_lanes (answer n): the lanes are in memory only", once
// applied: the read is done and lane[][] holds what it gave (taken sets, defaults for the rest): the pack resets the
// pattern positions and the OWN copies and publishes both records.
enum { EU_SAY_NONE = 0, EU_SAY_FORM = 1, EU_SAY_FULL = 2, EU_SAY_OFF = 3 };
struct EuKeepSay { eu_u32 what, hosts, applied; int answer; };

static inline void eu_keep_told(EuKeep* k, eu_u32 how) {
    if (how == (eu_u32)EU_TOLD_LOADED || how == (eu_u32)EU_TOLD_MADE) k->load_waits = 1;
}
static inline void eu_keep_edited(EuKeep* k) {
    k->edit = 1;
    k->stand = EU_KEEP_STAND;
}
// What the frame does with the keep this frame. For EU_KEEP_SET, text holds the value to set.
enum { EU_KEEP_IDLE = 0, EU_KEEP_GET = 1, EU_KEEP_SET = 2 };
static inline eu_u32 eu_keep_same_as_held(const EuKeep* k, const char* text, eu_u32 n) {
    if (!k->held_len || k->held_len != n) return 0;
    for (eu_u32 i = 0; i < n; ++i) if (k->held[i] != text[i]) return 0;
    return 1;
}
static inline eu_u32 eu_keep_next(EuKeep* k, const EuLane (*lane)[4], char* text, eu_u32 room) {
    if (k->off) return EU_KEEP_IDLE;
    if (k->load_waits || !k->first_done) return EU_KEEP_GET;
    if (k->write_back) return eu_keep_write(text, room, lane) ? EU_KEEP_SET : EU_KEEP_IDLE;
    if (!k->edit) return EU_KEEP_IDLE;
    if (k->stand > 1u) { --k->stand; return EU_KEEP_IDLE; }
    k->stand = 0;
    eu_u32 n = eu_keep_write(text, room, lane);
    if (!n) return EU_KEEP_IDLE;
    if (eu_keep_same_as_held(k, text, n)) { k->edit = 0; return EU_KEEP_IDLE; }
    return EU_KEEP_SET;
}
static inline void eu_keep_hold(EuKeep* k, const char* text) {
    eu_u32 n = 0;
    while (text[n] && n + 1u < (eu_u32)EU_KEEP_HELD) { k->held[n] = text[n]; ++n; }
    k->held[n] = 0;
    k->held_len = text[n] ? 0u : n;                       // a text too long to hold is not held
}
static inline EuKeepSay eu_keep_said(EuKeep* k, eu_u32 what, int answer, eu_u32 hosts) {
    EuKeepSay s; s.what = EU_SAY_NONE; s.hosts = 0; s.applied = 0; s.answer = answer;
    if (what == EU_SAY_FORM) {
        for (eu_u32 h = 0; h < 3u; ++h)
            if ((hosts & (1u << h)) && k->said_form < (eu_u32)EU_KEEP_FORM_SAID) { ++k->said_form; s.hosts |= 1u << h; }
        if (s.hosts) s.what = what;
    } else if (what == EU_SAY_FULL) {
        if (!k->said_full) { k->said_full = 1; s.what = what; }
    } else if (what == EU_SAY_OFF) {
        if (!k->said_off) { k->said_off = 1; s.what = what; }
    }
    return s;
}
// After op1f_value_get answered `got` into text (got >= 0 its length).
static inline EuKeepSay eu_keep_got(EuKeep* k, int got, const char* text, EuLane (*lane)[4]) {
    EuKeepSay s = eu_keep_said(k, EU_SAY_NONE, got, 0);
    if (got == EU_ANS_NOT_NOW) return s;                   // asked again at the next frame, nothing said
    eu_u32 told = k->load_waits;
    k->load_waits = 0; k->first_done = 1;
    k->write_back = 0; k->edit = 0; k->stand = 0;          // an edit of the lanes before this load is not this tape's
    k->held_len = 0;
    if (got < 0 && got != EU_ANS_NO_FILE && got != EU_ANS_TOO_LARGE) {
        k->off = 1;                                        // the lanes stay as they are, in memory only
        return eu_keep_said(k, EU_SAY_OFF, got, 0);
    }
    EuKeepForm f; f.whole = 0; f.host_ok = 0;
    if (got >= 0) f = eu_keep_read(text, (eu_u32)got, lane);
    for (eu_u32 h = 0; h < 2u; ++h) if (!(f.host_ok & (1u << h))) eu_keep_defaults(lane[h], h);
    if (got == EU_ANS_NO_FILE) {
        if (told) k->write_back = 1;                       // a tape without ours (new): it gets the defaults
        s.applied = 1;
        return s;
    }
    if (f.whole && f.host_ok == 3u) {
        char canon[EU_KEEP_HELD];
        if (eu_keep_write(canon, sizeof canon, lane)) eu_keep_hold(k, canon);
        if (told) k->write_back = 1;
        s.applied = 1;
        return s;
    }
    s = eu_keep_said(k, EU_SAY_FORM, got, f.whole ? (~f.host_ok & 3u) : 4u);
    s.applied = 1;
    return s;
}
// After op1f_value_set answered `answer` for text.
static inline EuKeepSay eu_keep_was_set(EuKeep* k, int answer, const char* text) {
    if (answer == EU_ANS_NOT_NOW) return eu_keep_said(k, EU_SAY_NONE, answer, 0);   // set at the next frame
    k->write_back = 0; k->edit = 0; k->stand = 0;
    if (answer == 0) { eu_keep_hold(k, text); return eu_keep_said(k, EU_SAY_NONE, answer, 0); }
    if (answer == EU_ANS_TOO_LARGE) return eu_keep_said(k, EU_SAY_FULL, answer, 0);  // again after an edit or load
    k->off = 1;
    return eu_keep_said(k, EU_SAY_OFF, answer, 0);
}

#endif
