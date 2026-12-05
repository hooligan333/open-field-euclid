# euclid

Four Euclidean rhythm lanes for the synth and four for the drum. A lane spreads its hits as evenly as it can over its steps and plays one note, or one drum pad, on every hit. Switched on, the lanes play; no key needs to be held. A click of the `ochre` knob stops and starts them, and a take can start them.

![euclid's page on the synth: lane 1 chosen, 3 hits in 8 steps, a frame from the op1emu emulator](pictures/euclid-playing.png)

## Switch it on

`sequencer`

1. On the synth or the drum, open the list of sequencers and pick **euclid**. Pack sequencers come after the unit's own seven, in file-name order.
2. Press the sequencer key to switch it on.
3. The page stands in for the sequencer screen. The lanes start together at the next eighth of the clock.

Only the instrument you are on plays its lanes: the synth's lanes are silent while the drum is current, and the reverse.

> euclid never takes the sequencer key. With euclid off the page says **SEQ OFF: PRESS SEQ KEY**.

## The page

![The synth's page with shift held: NOTE, VEL, ACCENT and GATE, a frame from the op1emu emulator](pictures/euclid-shift.png)

- Top row: the chosen lane's four values, one for each knob, with the push of each knob written under it.
- The large ring is the chosen lane: one dot a step, clockwise from 12 o'clock. Hits are large ochre dots, rests small blue ones. The light dot is the current step, with a short red playhead just inside it.
- The lane's note or pad is in the centre (**C3**, **PAD 5**).
- Bottom row: the four lanes as small rings over `T1` to `T4`.
- Bottom line: **HOLD T+KEY: NOTE** and **SHIFT: MORE**. With `shift` held it reads **T1-T4: MUTE**.

## Choose a lane

`T1` / `T2` / `T3` / `T4`

1. Press a T key. That lane becomes the large ring.
2. Everything below acts on the chosen lane of the instrument whose page is shown.

![Lane 3 chosen: 7 hits in 16 steps, C4 in the ring, a frame from the op1emu emulator](pictures/euclid-lane-7-in-16.png)

## Steps, hits, rotate and rate

- `blue`: **STEPS**, 1 to 32
- `ochre`: **HITS**, 0 to the steps
- `grey`: **ROTATE**, 0 to steps - 1, round the ring
- `orange`: **RATE**, 1/2, 1/4, 1/4T, 1/8, 1/8T, 1/16, 1/16T, 1/32

Turn a knob and the ring follows. Lowering **STEPS** lowers **HITS** and **ROTATE** with it when they no longer fit. Every value but **ROTATE** stops at its ends. The short grey mark outside the ring shows where **ROTATE** moved the first hit.

> Click `grey` (press it and let it come up without turning) to set **ROTATE** back to 0, with or without `shift`.

## With shift

hold `shift`

1. Hold `shift`. The top row swaps to **NOTE**, **VEL**, **ACCENT** and **GATE**.
2. Turn a knob to set the value.

- `blue`: **NOTE**. Synth 0 to 127, a semitone a detent. Drum **PAD** 1 to 24.
- `ochre`: **VEL**, the velocity of the accented hit (the first hit from step 0), 7 to 127, 8 a detent
- `grey`: **ACCENT**, 0 to 7. Every hit but the accented one is that many eighths softer. At 0 all hits are equal.
- `orange`: **GATE**, how long a note lasts: 1/4, 1/2, 3/4 or FULL of a step

A small grey `^` over a hit marks the accent when **ACCENT** is above 0.

## Mute a lane

`shift` + `T1` / `T2` / `T3` / `T4`

1. Hold `shift` and press the T key of the lane.
2. Hold `shift` and press it again to unmute.

A muted lane keeps stepping and plays nothing. The page shows **MUTED** under the centre and strikes its small ring through. The lane is not chosen by this.

## Patterns

`orange`

1. Click `orange`: the chosen lane takes the next pattern's steps, hits, rotation and rate. Its name shows under **PUSH: PATTERN**.
2. Hold `shift` and click `orange` to go back one.

![Lane 4 on the pattern BOSSA, its name under PUSH: PATTERN, a frame from the op1emu emulator](pictures/euclid-pattern.png)

The twelve patterns, in order: TRESILLO, CINQUILLO, 2+3, 2+2+3, 2+2+2+3, BELL 12/8, 5 IN 12, BOSSA, 7 IN 16, 9 IN 16, 11 IN 24, 13 IN 24. The list wraps round. Note, velocity, accent, gate and mute stay as they are.

The first entry is the lane's own values, as you left them, and shows no name. Turning **STEPS**, **HITS**, **ROTATE** or **RATE** puts the lane back on its own values.

## Stop and start

`ochre`

1. With euclid's page up, click `ochre`: press it and let it come up without turning.
2. The shown instrument's lanes stop. A note that sounds ends at the next tick.
3. The hint under **HITS** now reads **PUSH: START**, and the large ring says **STOPPED** under the note, with no playhead.
4. Click `ochre` again. All lanes start from step 0: at once when the tape stands, at the next eighth when the tape plays or an external MIDI clock leads.

![The same page stopped: PUSH: START under HITS, STOPPED under C3, no playhead, a frame from the op1emu emulator](pictures/euclid-stopped.png)

Each instrument stops and starts on its own: the synth can be stopped while the drum plays.

> With `shift` held the click does nothing. The click also counts with euclid switched off: switched on later, the lanes stay stopped until you click. Stopped lasts through changes of instrument, screen and tape, but not over a power-off: after switching the unit off and on, euclid plays again.

> If euclid's picture cannot be used, the plain page it paints shows **STOPPED** without the hint.

## Start with a recording

`record`, then a key

With the lanes stopped, a take can start them.

1. On euclid's page, click `ochre` to stop the lanes. euclid must stay switched on, and the tape standing.
2. Hold `record`. The tape's screen comes up.
3. Press any keyboard key, or send a MIDI note. The take starts, and the lanes start from step 0 with it.
4. Let go of `record`. The lanes go on.
5. Press `stop`. The tape stops, and euclid goes back to stopped.

That key does not sound, and it never sets a lane's note, on any screen. Keys pressed once the lanes have started sound as usual.

> Back to stopped on the tape's stop means playing the take back is not doubled by euclid: its notes are on the tape. Click `ochre` to play again.

> If no take starts within an eighth of the key, the lanes start by themselves, an eighth late, and the tape's stop then does not stop them. Lanes started by a click never stop by themselves.

What does not start euclid:

- `record` let go with no key
- `record` held, then `play`, with no key
- `shift` + `record`, then a key
- a tape that is already playing when `record` goes down (an overdub): your keys sound as usual
- a key pressed after `record` is let go
- euclid switched off with the sequencer key: the key sounds and starts the take, and the lanes stay stopped

With the lanes playing, `record` and a key work as before: the key sounds.

> Coming back to euclid's page with `record` still held disarms the start. Let go of `record` first. Under an external MIDI clock the tape counts as standing, so an overdub is not protected there: the first key is taken and the lanes start.

> While no tick comes (a sound loading, an external MIDI clock stopped), every key pressed with `record` held on stopped lanes is taken, not only the first.

## Restart on the beat

`blue`

1. Press `blue` down, with or without `shift`.
2. Every lane goes back to step 0 at euclid's next beat, at most one beat later.

The page shows nothing at the push; the playheads jump at that beat. With no ticks (tape and clock stopped) nothing happens until ticks come.

> Stopping and playing the tape also puts the lanes back on the beat.

## Give a lane a note

hold `T1`, then play a key

1. Hold the lane's T key. The bottom line says **PLAY A KEY OR MIDI NOTE**.
2. Press a keyboard key, or send a MIDI note (0 to 127).
3. The note shows at once in the ring's centre. After you let go of the T key, **LANE 3: F4** (or **LANE 3: PAD 7**) shows for 2 seconds.

The key still sounds, so you hear what you chose. With two T keys down, the one pressed last takes the note.

> euclid has to be switched on. With it off, nothing is assigned and the page says **SEQ KEY: ON TO SET NOTES**. Notes are absolute: the octave keys do not move them.

## The drum

On the drum the same page plays pads. A pad shows as **PAD n** for notes 53 to 76 (n = note - 52), otherwise as **N 40**. The **NOTE** knob with `shift` held steps through **PAD 1** to **PAD 24**.

![The drum's page playing, lane 1: PAD 1, a frame from the op1emu emulator](pictures/euclid-drum.png)

Which drum sound a pad note plays depends on the kit. The default lanes use PAD 1, 3, 5 and 8. On the remote run on a unit of 2026-11-29, lane 2 (PAD 3) was silent on that kit.

## With the tape

euclid has one clock for both instruments.

- Tape playing: the lanes follow the tape's clock and restart together at step 0 when the tape starts.
- Tape stopped: the lanes keep running on the unit's own clock.
- External MIDI clock: the lanes follow it the same way.
- Lanes of different lengths drift against each other and meet again where their cycles line up.

The unit gives a sequencer only a count of the eighth, not the beat or the bar. Switched on in the middle of a bar, a 1/4 or 1/2 lane can sit on the off-beat until you stop and play the tape. The restart with `blue` lands on euclid's own beat, which is the tape's beat only after a tape start.

When there is no tick for half a second the bottom line says **NO TICKS: PRESS PLAY**.

## What is kept

Both lane sets, the synth's and the drum's, mutes included, are kept with the tape.

- A lane is saved as its steps, hits, rotation, rate, note, velocity, accent, gate and mute.
- A new tape gets the default lanes. A copy of a tape carries the original's lanes.
- Not kept: the chosen lane, which pattern a lane is on, and stopped.
- An edit made in the half second before you switch to another tape is not kept on the old tape.

> The drum's lanes are kept with the tape, not with the kit.
