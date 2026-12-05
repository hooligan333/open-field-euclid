# euclid: the full guide

euclid is a sequencer pack for the OP-1 Field. It plays four Euclidean rhythm lanes on the synth and four on the
drum. A lane spreads a number of hits as evenly as possible over a number of steps (Bjorklund's rule, as Toussaint
gives it in "The Euclidean Algorithm Generates Traditional Musical Rhythms", 2005), and plays one note or drum pad on
every hit. Many traditional rhythms come out of this rule, and twelve of them are in a pattern list. No key needs to
be held: switched on, the lanes play.

This is version 4. It uses only the public pack interface (a level-5 sequencer and a level-7 keep with the tape; the
card is level 7), changes no firmware place and has no folder. It loads on open-field base 26 and later; the keep is
fully safe from base 27 on (see "Known limits"). It was built against open-field 0.31 (base 49); version 2 ran on a unit with open-field 0.33 (base 51); versions 3 and 4 ran in the emulator on bases 49 and 51, and by hand on a unit last read as base 51. For a
shorter how-to see [../manual.md](../manual.md); the front page is [../README.md](../README.md).

## Status of version 4

Version 4 adds two things: a way to stop and start the lanes, and a way to start them with a tape recording. If you do
not use the new gestures, nothing you play changes: version 3's lanes load unchanged, and only the log has a new line.
One more thing differs: the record key's down is now handed to euclid (answered "seen", so the tape and the unit still
get it). It is a level-7 pack of 59,960 bytes; it changes no firmware place and has no folder.

- On a unit (OP-1 Field, OS 1.7.3; open-field 0.33, base 51, when last read on 2026-12-02): version 4 was copied onto
  the unit and used by hand on 2026-12-04, and the report was that it is good. Which steps were run was not said, and
  no log was sent. Not reported one by one: the start with a MIDI keyboard, record let go with no key, an overdub, and
  the take played back.
- In the emulator (op1emu running the unit's firmware, open-field base 49 and 51), 2026-12-04, on the published pack:
  every check of stop and start passed; so did the start with a recording by a key and by a MIDI note, the return to
  stopped when the tape stops, an overdub left alone, and version 3's behaviour when the lanes play. The hung-note
  test of version 3 passes. Of version 2's 92 older checks, 91 pass; one picture judgement (a lane at 32 steps, then
  back at 8) fails for the test's own reason: the frame shows the lane as it should be and the judgement depends on
  which step is current when the frame is taken. In the emulator, record's up with no key starts a take by itself;
  the unit was not tried for that.
- Version 3 ran on the unit by hand on 2026-12-04, the report being that it works well, and in the emulator the same
  day: the hung note below shows with version 2 in 10 of 10 tries and with version 3 in none.
- Version 2 ran on the unit by remote control over USB on 2026-12-02 (open-field 0.33, base 51): the page, the keys and
  knobs, patterns, mutes, assigning a note and the blue knob's restart passed. Not run there, or not judged: whether
  the page can be read on the panel, the small rings, the dense 32-step ring, and a T key with a key while euclid is
  off.
- Version 1 ran on the unit by remote control on 2026-11-29, open-field 0.31 (base 49) (35 checks passed, none failed)
  and by hand on 2026-12-01, where the answer was that everything worked and that the page was dense. Version 2
  redrew the page: one lane in focus, one large ring.

## Stop and start (version 4)

Each instrument's lanes are playing or stopped, each on its own. The synth can be stopped while the drum plays.

![The synth's page stopped: PUSH: START under HITS, STOPPED under C3, no playhead](../pictures/euclid-stopped.png)

A frame from the op1emu emulator running euclid 4, enlarged 2 times (not a photo of a unit): the same page as the first
picture below, stopped.

- **Stop:** with euclid's page up, click the second knob (ochre): press it and let it come up without turning. The
  shown instrument's lanes stop. A note that sounds ends at the next tick. No lane plays until you start it again.
- **What stopped looks like:** the word `STOPPED` in the large ring, in light grey, under the note. The ring has no
  playhead and no current step; the small rings show no current dots. The hint under the second knob's value reads
  `PUSH: START` (playing, it reads `PUSH: STOP`). With shift held, the hint is hidden and `STOPPED` stays. The mark
  shows only on euclid's page, for the instrument the page shows; the unit's own "playing" mark goes off while that
  instrument is stopped.
- **Start:** click the second knob again. All lanes start from step 0. With the tape standing they start at the next
  tick, at once. With the tape playing, or under a MIDI clock, they start at the next eighth, on the clock's grid, as
  when switched on. The other instrument's lanes are set back to step 0 too (euclid has one clock), but they are silent
  while it is not the current instrument.
- **Shift + click** of the second knob does nothing. A click with a T key held, or while `LANE 3: F4` shows, works as
  any click.
- **With euclid switched off,** or while no tick comes (a sound loading, an external MIDI clock stopped), the click
  still counts: the page shows `STOPPED` at once, and a sounding note ends at the next tick. Switched on later, the
  lanes stay stopped until you click.
- **Not kept.** After a power-off euclid plays again. Stopped lasts through changes of instrument and screen, the
  sequencer key's off and on, and tape changes, until you start it or switch the unit off. The lanes, the page and the
  tape's kept form are not touched.

## Starting with a recording (version 4)

With euclid stopped, hold record and press a key: the take starts, and euclid starts with it from step 0.

1. Stop euclid (click the second knob). Euclid must be switched on (the sequencer key); the tape standing.
2. Hold record. The tape screen comes up.
3. Press any keyboard key, or play a MIDI note. The take starts, and the lanes start from step 0 with it, step 0 once.
4. That key does not sound, and it never changes a lane's note. This holds on every screen. A lane's note is set only
   as before: euclid's page up and a T key held. (Chords: keys that come after the lanes have started sound as usual; keys
   that come before euclid's next tick are taken too, see "Limits".)
5. Let go of record. The lanes go on.
6. Press the tape's stop key. The tape stops and euclid goes back to stopped, so playing the take back is not doubled
   by euclid: its notes are on the tape. Click the second knob to play again.

Lanes started by the click never stop by themselves. If no take runs within an eighth of the key (the tape's clock is
not seen), the start counts as a plain one, and a later stop of the tape does not stop the lanes.

**What does not start euclid.** Each of these leaves a stopped euclid stopped:

- record held and let go with no key (a take may still start; euclid stays stopped);
- record held, then play, with no key;
- shift + record, then a key;
- the tape already playing when record goes down (an overdub, a punch-in): your keys sound as usual, and nothing is
  taken;
- a key pressed after record is let go;
- euclid switched off with the sequencer key: the key sounds and starts the take, and the lanes stay stopped, also
  once switched on.

Record held on a standing tape, then play, then a key: the key is taken and the lanes start on the tape's grid (at
once if the tape started less than an eighth before, else at its next eighth). With the lanes playing, record and a key
do what they did in version 3: the key sounds.

**Limits.**

- While no tick comes (a sound loading, an external MIDI clock stopped), every key pressed with record held on a
  stopped euclid is taken, not only the first.
- Under an external MIDI clock the tape counts as standing, so an overdub is not protected there: with euclid stopped,
  the first key is taken and silent, and the lanes start.
- Come back to euclid's page with record still held, and the start is disarmed. Let go of record first.
- If the take does not start within an eighth, the lanes start by themselves, an eighth late.
- The painted fallback page shows `STOPPED` and no hint.
- That the unit starts the take on a key that euclid takes, and that this key is silent, was seen in the emulator; on
  the unit it was not reported one by one (see Status).

## What version 3 mends

A note could hang, in versions 1 and 2. With euclid playing, go to the other instrument and come back (for example the
drum key, then the synth key), then open the sequencer's screen while a lane's note sounds: that note could stay on,
and its lane went silent until euclid was switched off. It was found in the emulator and not seen on the unit in one
try (it needs a note sounding at that moment).

The cause: after an instrument change the base tells the pack "switched on" late, at the next entry of the sequencer's
screen. Versions 1 and 2 then forgot their sounding notes, which the base had not ended, so every later start of that
note was refused. Version 3 ignores that "switched on"; only a stop makes it forget its notes. One function of the
pack changed; the pack has the same size as version 2 (54,338 bytes). Lanes kept on a tape by version 2 load unchanged.

What a player may notice: in version 2 that late "switched on" also made the lanes wait for the next eighth and start
again at step 0. In version 3 opening the sequencer's screen changes nothing that plays. One limit: if the firmware
restarts the count in that one moment, the lanes do not follow it; they stay on their grid, off the new beat. No note
is affected. The blue knob's push, or stopping and playing the tape, puts the lanes back on the beat.

## What changed in version 2 (for readers who knew version 1)

- One large ring for the chosen lane, in place of four concentric rings; the four lanes are small rings over T1 to T4.
- One row of four values in the knobs' colours, with each knob's push written under it; shift held swaps the row to
  NOTE, VEL, ACCENT and GATE. Version 1 showed both rows at once.
- The pattern's full name stays under `PUSH: PATTERN` for as long as the lane is on it. Version 1 showed it for 2 s
  as a hint and kept a short name (`TRES`, `5/16`) in a lane list; on the lane's own values it showed `OWN`, which is
  gone: no name shows then.
- The clock and its tempo (`TAPE 120.00`, `OWN 100.00`, `MIDI 98.50`) are no longer on the page.
- The bottom line has one message: `PLAY A KEY OR MIDI NOTE` while a T key is held (version 1: `PRESS A KEY` /
  `FOR LANE 3`), `SEQ KEY: ON TO SET NOTES` with euclid off (version 1: `SEQ KEY: ON` / `TO ASSIGN`).
- The one change outside the page: with two T keys down, letting go of the one pressed last now chooses the one still
  held, so the large ring always shows the lane a keyboard key would go to (version 1 left the chosen lane as it was).
  A T key pressed within the 2 s of `LANE 3: F4` ends that message.
- Lanes kept on a tape by version 1 load unchanged: the kept form is the same.

## Picking it

1. Install `euclid.pack` beside `base.pack` (disk mode: copy it into the `packs` folder).
2. On the synth, or on the drum, open the list of sequencers and pick `euclid`. Pack sequencers come after the unit's
   seven, in pack file-name order, so `euclid` comes before `kotekan` and `maqam`. Switch it on with the sequencer
   key. euclid never takes the sequencer key.
3. Its page stands in for the sequencer screen. The lanes start together at the next eighth of the clock (at most an
   eighth later).

Only the current instrument ticks: the synth's lanes are silent while the drum is current, and the reverse.

## The page

![euclid's page on the synth with lane 1 chosen, a frame from the op1emu emulator](../pictures/euclid-playing.png)

All the pictures are frames from the op1emu emulator running euclid 4, enlarged 2 times (not photos of a unit). The one
above is the synth's page playing, lane 1 chosen. Below: the same page with shift held, lane 3 chosen (7 hits in 16
steps), lane 4 on the pattern BOSSA, and the drum's page.

![The page with shift held: NOTE, VEL, ACCENT and GATE](../pictures/euclid-shift.png)

![Lane 3 chosen: 7 hits in 16 steps](../pictures/euclid-lane-7-in-16.png)

![Lane 4 on the pattern BOSSA, its name under PUSH: PATTERN](../pictures/euclid-pattern.png)

![The drum's page playing, lane 1: PAD 1](../pictures/euclid-drum.png)

- **Top row:** the chosen lane's four values, each in its knob's colour, with its label to its left: STEPS (blue),
  HITS (ochre), ROTATE (light grey) and RATE (the fourth knob, orange; the page draws its value in red). While shift is held the row shows NOTE, VEL, ACCENT and GATE
  instead, the values the knobs turn with shift held.
- **Knob hints** under the values: `PUSH: RESTART` under the first knob, `PUSH: STOP` or `PUSH: START` (version 4)
  under the second, `PUSH: ZERO` under the third and `PUSH: PATTERN` under the fourth. With shift held the second has
  no hint, the fourth reads `PUSH: PREVIOUS`, and the third has no hint: **its click still sets ROTATE back to 0 with
  shift held**; there was no room for the hint. A "push" of the grey or orange knob
  is a click: press it and let it come up without turning.
- **The pattern's name**, right under `PUSH: PATTERN`, for as long as the chosen lane is on a pattern (`TRESILLO`,
  `BOSSA`, ...). On the lane's own values no name shows.
- **The large ring** is the chosen lane: one dot a step, clockwise from 12 o'clock. Hits are large ochre dots, rests
  small blue ones; the current step is light grey (larger on a hit), with a short red playhead just inside it. Its
  note or pad is in the centre (`C3`, `PAD 5`).
- **The start tick**, a short grey mark outside the ring, shows where ROTATE moved the pattern's first hit. The lanes
  still restart, cycle and count the accent from step 0 at 12 o'clock. With shift held the start tick gives way to a
  small grey `^` over the accented hit (when ACCENT is above 0), and the other hits are drawn a little smaller.
- **A muted lane** shows `MUTED` under the centre and its ring dimmed.
- **Stopped (version 4)** shows `STOPPED` in light grey under the note (under `MUTED` if the lane is muted), no
  playhead and no current step, and `PUSH: START`. It is not `SEQ OFF: PRESS SEQ KEY`, which is euclid switched off.
- **Bottom row:** the four lanes as small rings over T1 to T4. A lane not chosen shows its hits as small grey dots and
  its current step as a light dot; the chosen lane's small ring is drawn bright and shows only its current step (its
  rhythm is on the large ring). A muted lane's small ring is struck through.
- **Bottom line:** `HOLD T+KEY: NOTE` and `SHIFT: MORE`; with shift held `T1-T4: MUTE`. A message takes its place when
  one is due (see "The hints").

If the picture cannot be used, euclid paints the values, lane numbers, pattern, note, `MUTED` and the bottom line in
the base's own letters over the same large ring, without the small rings.

## The controls

Everything acts on the chosen lane of the instrument whose page is shown.

| Knob, turned | Without shift | With shift held |
| --- | --- | --- |
| the first knob (blue, leftmost) | STEPS, 1 to 32 | NOTE: synth 0 to 127, a semitone a detent; drum PAD 1 to 24 |
| the second knob (ochre) | HITS, 0 to the steps | VEL (velocity), 7, 15, 23 ... 127, 8 a detent |
| the third knob (grey) | ROTATE, 0 to steps - 1; wraps around the ring | ACCENT, 0 to 7 |
| the fourth knob (orange, rightmost) | RATE: 1/2, 1/4, 1/4T, 1/8, 1/8T, 1/16, 1/16T, 1/32 | GATE: 1/4, 1/2, 3/4 or FULL of a step |

Every value but ROTATE stops at its ends. Lowering STEPS lowers HITS and ROTATE with it when they no longer fit.
Turning STEPS, HITS, ROTATE or RATE by hand puts the lane back on its own values (see "The patterns").

| Press | Does |
| --- | --- |
| T1 to T4 (the first to fourth key under the screen) | Choose lane 1 to 4: it becomes the large ring. Held while a keyboard key or a MIDI note comes: give the lane that note (below). |
| shift + T1 to T4 | Mute or unmute that lane. It does not choose the lane. A muted lane keeps stepping but plays nothing. Several shift + T presses in quick succession each count. |
| press the first knob (blue, leftmost) down, with or without shift | Restart (`PUSH: RESTART`): every lane goes back to step 0 at euclid's next beat (see "The clock"). The page shows nothing at the push; the playheads jump to step 0 at that beat, and with no ticks (tape and clock stopped) nothing happens until ticks come. |
| click the third knob (grey): press it and let it come up without turning | ROTATE of the chosen lane back to 0 (`PUSH: ZERO`), with or without shift. |
| click the fourth knob (orange, rightmost) | The next pattern for the chosen lane (`PUSH: PATTERN`). With shift held: the previous one (`PUSH: PREVIOUS`). Its name shows under the hint while the lane is on it. |
| click the second knob (ochre) (version 4) | Stop the shown instrument's lanes, or start them (`PUSH: STOP`, `PUSH: START`). With shift held: taken, nothing happens. |
| record held, then a keyboard key or a MIDI note, with the lanes stopped, euclid on and the tape standing when record went down (version 4) | The take starts and the lanes start with it from step 0; that key does not sound and sets no note. Its up does nothing. |
| press the second knob down; press the third or fourth knob down; the first knob's click | Taken and ignored, so the stock sequencer controls never see it. |

A click is what the firmware sends when a pressed knob comes up without having been turned, so a grey or orange knob
pushed while turning changes nothing. Everything else is left to the unit: the keyboard, shift, the octave keys, the
sequencer key, the mode keys, the help key and the metronome key. You can play along on the keyboard.

**Giving a lane its note or pad.** While euclid is switched on, hold the lane's T key and press a keyboard key or send
a MIDI note (any of 0 to 127). While the T key is held the bottom line says `PLAY A KEY OR MIDI NOTE`. That note
becomes the lane's note, shown at once in the large ring's centre, and the bottom line shows `LANE 3: F4` (or
`LANE 3: PAD 7`) for 2 s after you let go of the T key (a T key pressed in those 2 s ends it). The key still sounds,
so you hear what you chose; if you keep holding it, the lane's next note ending on that pitch cuts it. With two T keys
down, the one pressed last is chosen and takes the note; let go of it and the other one is chosen and takes the note
again. While euclid is off, the key callback is not called, so nothing is assigned; the page then shows
`SEQ KEY: ON TO SET NOTES`. Notes are absolute: the octave keys do not move the lanes' notes.

**Notes shown.** Synth: `C#4`, with MIDI 60 = C4 (0 is `C-1`). Drum: `PAD n` for notes 53 to 76 (n = note - 52;
the interface docs number MIDI input to the 24 keys from note 53, so PAD 1 should be the first key's sound, but
nothing documents which drum sound each note plays; only the unit can confirm it), otherwise `N 40`. A drum note outside
53 to 76 comes only by assigning a MIDI note; the first turn of the NOTE knob from it goes to the nearest pad (PAD 1
or PAD 24).

## Velocity, accent and gate

- **VEL** is the velocity of the lane's accented hit: the first hit of the cycle as played (the hit on step 0, or the
  first after it).
- **ACCENT** makes every other hit of the lane `accent` eighths softer: velocity × (8 - accent) / 8, at least 1. At 0
  all hits are equal. Rotating a pattern moves the hits under the accent; it stays on the first hit from step 0.
- **GATE** is how long each note lasts: a quarter, half, three quarters or all of the step. A FULL note ends at the next
  step, just before that step's note.
- When two lanes of one instrument hit the same note on the same pulse, the later lane retriggers it. Two drum lanes
  can share a pad this way.

## The patterns

A click of the orange knob gives the chosen lane the next pattern's steps, hits, rotation and rate; shift + click goes
back. The list wraps around. Note, velocity, accent, gate and mute stay as they are.

The first entry of the list is the lane's own values, as you left them; no name shows for it. On the first click
away from them, euclid keeps a copy of the lane's steps, hits, rotation and rate; coming back to the first entry
(shift + click orange, or clicking on around the list) puts them back. A hand turn of STEPS, HITS, ROTATE or RATE, or a
grey click that changes ROTATE, puts the lane back on its own values as they now stand, and the name goes.

The page shows the pattern's whole name (the first column below, without the part in brackets) under
`PUSH: PATTERN` for as long as the chosen lane is on it. The short names in brackets were version 1's and are no
longer shown.

| # | Name (version 1's short name) | Hits in steps | Rate | Rotation | Pattern (x a hit) | Known as (Toussaint 2005) |
| --- | --- | --- | --- | --- | --- | --- |
| 1 | TRESILLO (TRES) | 3 in 8 | 1/16 | 0 | `x..x..x.` | the Cuban tresillo |
| 2 | CINQUILLO (CINQ) | 5 in 8 | 1/16 | 0 | `x.xx.xx.` | the Cuban cinquillo |
| 3 | 2+3 | 2 in 5 | 1/8 | 0 | `x.x..` | khafif-e-ramal, a 13th-century Persian rhythm |
| 4 | 2+2+3 | 3 in 7 | 1/8 | 0 | `x.x.x..` | the Bulgarian ruchenitza |
| 5 | 2+2+2+3 (4/9) | 4 in 9 | 1/8 | 0 | `x.x.x.x..` | the Turkish aksak |
| 6 | BELL 12/8 (BELL) | 7 in 12 | 1/8T | 9 | `x.x.xx.x.x.x` | the West African standard bell pattern |
| 7 | 5 IN 12 (5/12) | 5 in 12 | 1/8T | 0 | `x..x.x..x.x.` | a Venda clapping pattern (South Africa) |
| 8 | BOSSA (5/16) | 5 in 16 | 1/16 | 10 | `x..x..x...x..x..` | the bossa nova rhythm (Brazil) |
| 9 | 7 IN 16 (7/16) | 7 in 16 | 1/16 | 0 | `x..x.x.x..x.x.x.` | a Brazilian samba rhythm |
| 10 | 9 IN 16 (9/16) | 9 in 16 | 1/16 | 0 | `x.xx.x.x.xx.x.x.` | a rhythm of the Central African Republic |
| 11 | 11 IN 24 (11/24) | 11 in 24 | 1/16T | 0 | `x..x.x.x.x.x..x.x.x.x.x.` | a rhythm of the Aka people of Central Africa |
| 12 | 13 IN 24 (13/24) | 13 in 24 | 1/16T | 0 | `x.xx.x.x.x.x.xx.x.x.x.x.` | another rhythm of the Aka people |

The names in the last column are as Toussaint's paper gives them for these (hits, steps) pairs; they were not checked
against other sources here. The patterns themselves are checked on the computer against his published forms.

**Rotation** moves every hit that many steps later, around the ring.

## The rates

The clock counts 96 pulses a quarter note. A step lasts:

| RATE | 1/2 | 1/4 | 1/4T | 1/8 | 1/8T | 1/16 | 1/16T | 1/32 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Pulses a step | 192 | 96 | 64 | 48 | 32 | 24 | 16 | 12 |

The T rates are triplets: three 1/4T steps take a half note. Step k of a lane falls exactly k steps' pulses after the
lanes' last start, at any tempo, so lanes of different lengths drift against each other and meet again where their
cycles line up. A RATE change takes effect at the next pulse, on the new rate's grid.

## The default lanes

Both instruments get the same lanes; only the notes differ.

| Lane | Pattern | Rate | Rotation | Velocity | Accent | Gate | Synth note | Drum pad |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| 1 | 3 in 8, the tresillo `x..x..x.` | 1/16 | 0 | 111 | 2 | 1/2 | C3 | PAD 1 (note 53) |
| 2 | 2 in 8 `..x...x.` (a backbeat) | 1/8 | 2 | 103 | 0 | 1/2 | G3 | PAD 3 (note 55) |
| 3 | 7 in 16 `x..x.x.x..x.x.x.` | 1/16 | 0 | 79 | 3 | 1/2 | C4 | PAD 5 (note 57) |
| 4 | 4 in 9 `x.x.x.x..` (2+2+2+3) | 1/16 | 0 | 95 | 2 | 1/2 | G4 | PAD 8 (note 60) |

Lane 1 repeats twice a 4/4 bar, lanes 2 and 3 once a bar. Lane 4 is 9 sixteenths long, so it drifts against the
others and meets them again every 9 bars.

## The clock: how it follows the tape

euclid has one clock for both instruments. Every tick moves all eight lanes; only the current instrument's four sound.

- **Tape playing:** the lanes follow the tape's clock. When the tape starts (the clock turns to the tape, or the
  firmware says the count jumped), all lanes restart together at step 0.
- **Tape stopped:** the lanes keep running on the unit's own clock. euclid does not restart them when the tape stops
  (unless the firmware marks a jump of the count there, which only the unit can tell).
  Lanes started with a recording go back to stopped when the tape stops (see "Starting with a recording").
- **External MIDI clock:** the lanes follow it the same way, restarting when the count jumps.
- **Switched on:** the lanes start together at the next eighth of the clock (pulse 0 of the firmware's 48-pulse count),
  or on the third tick if that count stands still.
- **Switching synth and drum** with euclid on both: the returning instrument's lanes are where the clock carried them,
  in step, as long as the switch leaves no gap longer than an eighth (only the unit can tell). Coming back from an instrument without euclid, they start again as when switched on.
- **Realign** (press the blue knob): every lane goes back to step 0 at euclid's next beat, at most one beat later.
- **Gaps:** no tick comes while a sound is loading or while an external MIDI clock is stopped. A note that sounds then
  rings until ticks come back or euclid is switched off. The first tick after a gap longer than an eighth (and over
  100 ms) ends every sounding note first; the lanes then start together at the next eighth.

**What locks to the tape's beat.** The firmware hands a sequencer only a count of the eighth (0 to 47), not the beat
or the bar. Under a playing tape the lanes lock to the eighths at once, but to the beat and the bar only when the tape
starts (or the firmware restarts the count). Switched on in the middle of a bar, a 1/4 or 1/2 lane can sit on the
off-beat until the tape is stopped and played again. The blue knob's realign lands on euclid's own beat, counted from
its last restart, which is the tape's beat only after a tape start.

## The hints

The bottom line shows the first of these that applies:

| When | The bottom line |
| --- | --- |
| euclid is switched off | `SEQ OFF: PRESS SEQ KEY`; with a T key held `SEQ KEY: ON TO SET NOTES` |
| no tick for 30 frames (half a second) | `NO TICKS: PRESS PLAY` |
| a T key held | `PLAY A KEY OR MIDI NOTE` |
| for 2 s from the T key's up after an assignment | `LANE 3: F4` (or `LANE 2: PAD 5`) |
| shift held | `T1-T4: MUTE` |
| otherwise | `HOLD T+KEY: NOTE` and `SHIFT: MORE` |

(Version 4) `STOPPED` is in the ring, not on this line, and shows under any message.

`NO TICKS: PRESS PLAY` also shows while a sound loads or while an external MIDI clock is stopped; PLAY then means that
clock's device. `MUTED` and a small ring's slash show under any message.

## What is saved

Both lane sets, the synth's and the drum's, mutes included, are kept **with the tape** as the value `euclid_lanes`
(level 7). A lane is saved as its steps, hits, rotation, pulses a step, note, velocity, accent, gate and mute.

- euclid sets the value once an edit has stood for 30 frames; the unit writes it to the tape when it saves the tape.
  An edit made in the half second (30 frames) before you switch to another tape is not set on the old tape: the unit
  tells euclid of the switch only after it, so reopening the old tape brings its lanes back without that edit.
- A new tape gets the default lanes. A copy of a tape carries the original's lanes.
- Not kept: the chosen lane and the pattern position, and (version 4) the stopped state: after a power-off euclid
  plays. After a tape loads, every lane is on its own values (no
  pattern name), the values it was saved with (a lane saved on a pattern comes back with that pattern's values).
- A value euclid cannot read (another version, or a lane out of range) gives that instrument the defaults, logs a line
  and is not written over until you edit a lane.
- The tape's values (4 KiB) are shared by every pack that keeps something with the tape. If they are full, euclid keeps
  the lanes in memory, logs one line and tries again after the next edit.
- The drum's lanes are kept with the tape, not with the kit: the interface does not tell a sequencer which drum slot
  is current.

## The log (version 4)

Take the newest file from the unit's `logs` folder. Version 4 adds these lines to version 3's:

- `euclid: run: stopped S D, clicks n, armed n, back n, record n, clock c, turns n`. `stopped S D` is 1 for a stopped
  synth and drum; `clicks` the clicks taken; `armed` the starts with a key; `back` the returns to stopped when the tape
  stopped; `record` the downs of the record key seen; `clock` the clock the last tick told (0 own, 1 tape, 2 MIDI);
  `turns` how often it turned to the tape. It is said at the same 600-frame check when a value moved, at most 30 a
  start. During a take from a standing tape `clock` should read 1 and `turns` grow.
- Said once: `euclid: the record key came down (mine m)`, at the first record down euclid saw.
- Said once, if it ever happens: `euclid: the record key's up did not come: cleared at the page's entry`.

## Known limits

- Version 4 on the unit: reported good, with the steps run not stated. The start with a MIDI keyboard, record let go
  with no key, an overdub and the take played back are not reported. The armed start rests on what the emulated unit did
  around record; whether the unit does the same is known only from that report.
- The tick's count (the pack's longest path) is 1,999 instructions against a bound of 2,000: one is spare, and a later
  change that adds to the tick must revisit the bound.
- Version 3's one change (the hung note) was checked on a computer and in the emulator only; whether the hung note
  shows on the unit with version 2 and not with version 3 is not known.
- A late "switched on" at the sequencer's screen no longer restarts the lanes; a firmware pulse reset in that one
  moment is not seen, and the lanes stay off the new beat until the blue knob's push or a tape stop and play.
- With shift held the third knob has no hint on the page, but its click still sets ROTATE to 0.
- The page's small marks (the 10 px hints, the 5 px rests, the 3 px small-ring dots, the 1 px start tick, accent mark
  and playhead) are drawn for the unit's screen; the page was seen on the unit on 2026-12-02, but whether the small
  marks read has not been judged. At 32 steps a small ring's dots touch.
- The picture is larger than version 1's (13,162 bytes of instructions against 9,194); its cost a frame on the unit is
  not known.
- The blue knob's restart shows nothing at the push itself; the lanes jump to step 0 at euclid's next beat.
- Only the current instrument ticks, so the synth's lanes stop while the drum is current, and the reverse.
- The lanes lock to the tape's beat and bar only from a tape start (see "The clock").
- A note sounding while a sound loads, or while an external MIDI clock is stopped, rings until ticks come back.
- Notes are absolute: the octave keys do not move them.
- Drum: euclid plays a pad by sending the pad's note (53 to 76). Which drum sound each note plays, whether velocity
  changes a hit, and whether GATE cuts it (that depends on the kit's play mode), only the unit can tell. On the remote
  run of 2026-11-29, drum lanes 1, 3 and 4 sounded and lane 2 (PAD 3) was silent on that kit; velocity changed the level
  and GATE did not change the hit's length.
- The synth has six voices; the lanes share them with your playing.
- With other sequencer packs installed (kotekan, maqam), the sequencer list has nine or more rows. The interface's
  docs say more than eight rows have not been tried on hardware.
- Below base 27: switching the sequencer off hides the page instead of darkening it, and a save in the frame where a
  new tape has just loaded can write the old tape's lanes into it. From base 27 on the base guards against this.
- With euclid switched off, holding a T key and playing a key assigns nothing.
- A knob turned or clicked within one frame (about 16 ms) of a T key edits the newly chosen lane, even when the turn
  came just before the T key: euclid sees what came since the last frame, not in what order.

## Tested

In the emulator, 2026-12-04, version 4 (the published pack, 59,960 bytes; open-field base 49, and base 51 for the stop
and start and the start with a recording): the click stops sounding notes within 100 ms and no lane plays in the 11 s
watched; the next click plays step 0
once on each lane; the page shows `STOPPED` and `PUSH: START` stopped and `PUSH: STOP` playing, and with shift held the
hint goes and `STOPPED` stays; record held with a key, and with a MIDI note, starts the take and the lanes with step 0
once, the key is not echoed and no lane's note changes; the tape's stop stops the lanes; an overdub leaves stopped
lanes stopped; the log's run line counts clicks, starts and returns; the hung-note test of version 3 passes (44 of 44);
of version 2's 92 older checks 91 pass and one picture judgement fails for the test's own reason (see Status). Not
driven there: a click under a playing tape, the click with euclid off, an armed start with euclid off, a start that
waits and no take comes.

In the emulator, 2026-12-04, version 3: the hung note shows with version 2 in 10 of 10 tries and with version 3 in
none, on open-field base 49 and 51; version 2's 92 checks pass again with version 3.

On a computer, on the pack's own code:

- The rule: every one of the 560 (hits, steps) pairs up to 32 steps against an independent Bjorklund, balance by brute
  force, and Toussaint's 22 published forms; every rotation; every pattern's mask.
- The clock: every rate and length over 64 bars, restarts, realign at each of the 96 pulses of a beat, synth/drum
  switches, missed ticks; 400,000 random events with every note ended exactly once and never more than 4 sounding.
- The pack's own code in a simulation of the base: every key and knob event against the controls above, assigning,
  patterns, mutes, the keep's load and save rules; the page in its states with every text in its room.
- Version 4: tests of the clock's stop and start and of the click and the record key, with altered copies that must
  fail them, including that an armed start changes no lane's note, with a T key held and the page still up, for keys and
  MIDI notes, synth and drum. With the new events off, the output is version 3's byte for byte.
- The build for the unit: no division, no library call, no float.
- Version 3: a test of a late "switched on" (between two ticks and inside a tick, for the synth and the drum, 26,745
  checks): no note call and no play position differs from a run without it, every note the pack starts is ended, no lane
  is refused; a copy with version 2's line fails it.
- Reviews of the design, the sequencer's timing and threads, and the player's view, and a final check that rebuilt the
  pack to the same bytes.

On a unit by remote control over USB (OS 1.7.3), version 2, 2026-12-02, open-field 0.33 (base 51): the page up on the
synth and the drum; the four lanes' notes; the top row swapping with shift, and NOTE and VEL turned with shift;
choosing lanes, mutes, patterns and back; assigning a lane a note; the blue push (every lane at step 0 together); the
grey knob's click (ROTATE 2 to 0, with and without shift); switching euclid off ends every note; after the drum key, the
synth key and the sequencer key every lane still sounded in that try.

Version 1 on a unit, by remote control over USB on 2026-11-29, open-field 0.31 (base 49): 35 checks passed, none failed (the four lanes' patterns and timing
from the unit's MIDI out, each lane alone, a pattern and back, realign, assigning, mutes, the tape's start and stop, five
synth/drum switches in step, switching off).

**Not tested on a unit:** version 4's steps one by one (see Status), among them whether the unit's take starts on a
key euclid takes, whether that key is silent by ear, whether record's up alone starts a take, and what the take holds
when played back; whether the page reads on the panel (hints, rests, small-ring dots, the start tick, the
playhead); whether the small rings stand over T1 to T4; a dense 32-step small ring; a T key and a key while euclid is
off; what the larger picture costs a frame; which drum sound each pad note plays and why lane 2 (PAD 3) was silent on
that kit; whether VEL and GATE change a drum hit on other kits; whether euclid plays after a real power-off without the
sequencer key; the keep across a tape switch, a new tape and a copy; an external MIDI clock; how long a note rings while
a sound loads; the sequencer list with nine or more rows.

## Files

- `euclid.pack`: the pack, version 4, 59,960 bytes.
- `source/`: `eu_rule.h` (the rule and patterns), `eu_player.h` (the clock and records), `eu_keep.h` (the kept form and
  the texts), `eu_tables.h` (the ring tables), `euclid_core.h` (includes the four), `euclid.cpp`, `recipe.json`, the
  picture's instructions (`euclid-page.svg.make`, `euclid_pictures.s`) and the generated card (`euclid_card.s`).
- `pictures/`: the pictures used in the manual and this guide.
- `manual.md`: the how-to-use manual. `changes.json`: the version's notes.
