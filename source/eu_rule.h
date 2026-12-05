// euclid: the rule (DESIGN.md section 3). Bjorklund's rule for k hits in n steps, rotation, the first hit and the
// pattern list. The same code on the computer (core/test, host/) and on the unit: no includes, no library call, no
// division or modulo, no float, no 64-bit type, no heap, no constructor, no struct copy. Calls nothing.
//
// A mask holds a pattern as bits: bit i = step i (1 = hit), steps 0..n-1, bits n..31 clear.
#ifndef EU_RULE_H
#define EU_RULE_H

#ifndef EU_TYPES_DEFINED
#define EU_TYPES_DEFINED
typedef unsigned int eu_u32;
typedef unsigned char eu_u8;
#endif

enum { EU_MAX_STEPS = 32 };

// The rates: index 0..7 (DESIGN.md section 2), pulses a step at 96 pulses a quarter in EU_RATE_PULSES.
enum { EU_RATE_1_2 = 0, EU_RATE_1_4 = 1, EU_RATE_1_4T = 2, EU_RATE_1_8 = 3, EU_RATE_1_8T = 4, EU_RATE_1_16 = 5,
       EU_RATE_1_16T = 6, EU_RATE_1_32 = 7, EU_RATES = 8 };
static const eu_u8 EU_RATE_PULSES[EU_RATES] = { 192, 96, 64, 48, 32, 24, 16, 12 };

// full(n): the n low bits set, 1 <= n <= 32 (full(32) = 0xFFFFFFFF); 0 for n = 0.
static inline eu_u32 eu_full(eu_u32 n) {
    return n >= 32 ? 0xFFFFFFFFu : ((1u << n) - 1u);
}

// Bjorklund (Toussaint 2005) for 0 <= k <= n <= 32; out-of-range input gives 0.
// k groups "x" (the front), n-k groups "." (the remainder). At least once, and until m = 0 or the remainder holds at
// most one group: m = min(front, remainder); the first m remainder groups are appended to the m front groups, which
// become the front; the leftover groups (of the front or of the remainder) become the remainder. Then the front and
// the remainder are concatenated. A group is its bits (bit j = its j-th step) and its length.
static inline eu_u32 eu_bjorklund(eu_u32 k, eu_u32 n) {
    if (n == 0 || n > EU_MAX_STEPS || k > n) return 0;
    eu_u32 bits[EU_MAX_STEPS];
    eu_u8 len[EU_MAX_STEPS];
    eu_u32 front = k, rest = n - k;
    for (eu_u32 i = 0; i < n; ++i) { bits[i] = i < k ? 1u : 0u; len[i] = 1; }
    eu_u32 m;
    do {
        m = front < rest ? front : rest;
        for (eu_u32 i = 0; i < m; ++i) {                 // front group i takes remainder group i (at front + i)
            bits[i] |= bits[front + i] << len[i];        // len[i] < 32: both groups hold a step, the sum <= 32
            len[i] = (eu_u8)(len[i] + len[front + i]);
        }
        if (front > m) {                                 // leftover front groups m..front-1 stay where they are
            rest = front - m;
        } else {                                         // leftover remainder groups move down after the new front
            eu_u32 left = rest - m;
            for (eu_u32 i = 0; i < left; ++i) { bits[m + i] = bits[front + m + i]; len[m + i] = len[front + m + i]; }
            rest = left;
        }
        front = m;
    } while (m != 0 && rest > 1);
    eu_u32 mask = 0, at = 0, groups = front + rest;
    for (eu_u32 i = 0; i < groups; ++i) { mask |= bits[i] << at; at += len[i]; }   // at <= 31 before each group
    return mask;
}

// Rotation r = 0..n-1 moves every hit r steps later: played[i] = base[(i-r) mod n].
static inline eu_u32 eu_rotate(eu_u32 m, eu_u32 n, eu_u32 r) {
    if (r == 0 || r >= n) return m;
    return ((m << r) | (m >> (n - r))) & eu_full(n);
}

// The first hit: the lowest step with a hit, 0 when the mask is 0. At most 32 shifts.
static inline eu_u32 eu_first_hit(eu_u32 m) {
    if (m == 0) return 0;
    eu_u32 i = 0;
    while (!(m & 1u)) { m >>= 1; ++i; }
    return i;
}

// A lane's mask: k hits in n steps, rotated by r.
static inline eu_u32 eu_mask(eu_u32 k, eu_u32 n, eu_u32 r) {
    return eu_rotate(eu_bjorklund(k, n), n, r);
}

// The pattern list (DESIGN.md section 3). Entry 0 is OWN (the lane as the owner left it; its values are unused).
// A click of the red knob gives the lane the next entry's steps, hits, rotation and rate; the list wraps.
struct EuPattern {
    char name[10];
    eu_u8 hits, steps, rot, rate;
};
enum { EU_PATTERN_OWN = 0, EU_PATTERNS = 13 };
static const EuPattern EU_PATTERN_LIST[EU_PATTERNS] = {
    { "OWN",        0,  0,  0, 0 },
    { "TRESILLO",   3,  8,  0, EU_RATE_1_16 },
    { "CINQUILLO",  5,  8,  0, EU_RATE_1_16 },
    { "2+3",        2,  5,  0, EU_RATE_1_8 },
    { "2+2+3",      3,  7,  0, EU_RATE_1_8 },
    { "2+2+2+3",    4,  9,  0, EU_RATE_1_8 },
    { "BELL 12/8",  7, 12,  9, EU_RATE_1_8T },     // x.x.xx.x.x.x 0xab5
    { "5 IN 12",    5, 12,  0, EU_RATE_1_8T },
    { "BOSSA",      5, 16, 10, EU_RATE_1_16 },     // x..x..x...x..x.. 0x2449
    { "7 IN 16",    7, 16,  0, EU_RATE_1_16 },
    { "9 IN 16",    9, 16,  0, EU_RATE_1_16 },
    { "11 IN 24",  11, 24,  0, EU_RATE_1_16T },
    { "13 IN 24",  13, 24,  0, EU_RATE_1_16T },
};

#endif
