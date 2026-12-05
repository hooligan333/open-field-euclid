# euclid

An [open-field](https://github.com/LaP0573/open-field) pack for the OP-1 Field on OS 1.7.3: **a sequencer with four Euclidean rhythm lanes for the synth and four for the drum.**

![euclid's page on the synth, lane 1 chosen: 3 hits in 8 steps](pictures/euclid-playing.png)

A frame from the op1emu emulator running euclid 4, enlarged 2 times; it is not a photo of a unit.

A lane spreads its hits as evenly as it can over its steps (Bjorklund's rule, as Toussaint gives it in 2005) and plays one note, or one drum pad, on every hit. Each instrument has four lanes. The page shows the chosen lane as one large ring and the four lanes as small rings over `T1` to `T4`. Twelve traditional rhythms are in a pattern list, such as the tresillo, the bossa nova and the 12/8 bell. The lanes follow the tape, and are kept with it. A click of the ochre knob stops and starts them, and a take can start them.

This is version 4. It is a level-7 pack: it changes no firmware place and makes no folder.

## Use

1. On the synth or the drum, open the list of sequencers and pick **euclid**. Switch it on with the sequencer key. The lanes play together at the next eighth.
2. `T1` to `T4` choose a lane. Shift + `T1` to `T4` mutes it.
3. Turn the knobs to shape the chosen lane:

| Knob | Turned | With shift held |
| --- | --- | --- |
| blue | steps, 1 to 32 | note (synth) or pad (drum) |
| ochre | hits | velocity |
| grey | rotate | accent |
| orange | rate, 1/2 to 1/32 and triplets | gate |

4. Click the orange knob for the next pattern (shift + click for the previous). Press the blue knob to restart every lane on the beat. Click the grey knob to set rotate to 0.
5. To give a lane its note, hold its `T` key and press a key or send a MIDI note.
6. Click the ochre knob to stop the shown instrument's lanes (the hint under HITS then reads `PUSH: START`, and the ring says `STOPPED`); click it again to start them from step 0.
7. To start the lanes with a take: with them stopped and the tape standing, hold `record` and press any key or send a MIDI note. The take starts and the lanes start with it; that key does not sound and sets no note. When the tape stops, the lanes go back to stopped.

![The same page stopped: PUSH: START under HITS, STOPPED under C3, no playhead](pictures/euclid-stopped.png)

A frame from the op1emu emulator running euclid 4, enlarged 2 times.

[manual.md](manual.md) has one card for each of these. [docs/euclid.md](docs/euclid.md) is the full guide: every control, the pattern table, the clock, what is kept, the limits.

## Status

Version 4 adds the stop and start click and the start with a recording. Without those gestures nothing you play changes.

- **On a unit** (OP-1 Field, OS 1.7.3; open-field 0.33, base 51, when last read on 2026-12-02): version 4 was copied onto the unit and used by hand on 2026-12-04, and the report was that it is good. Which steps were run was not said, and no log was sent. Not reported one by one: the start with a MIDI keyboard, record let go with no key, an overdub, the take played back.
- **In the emulator** (op1emu running the unit's firmware, open-field base 49 and 51), 2026-12-04, on this pack: every check of stop and start passed; so did the start with a recording by a key and by a MIDI note, the return to stopped, an overdub left alone, and version 3's behaviour when the lanes play; version 3's hung-note test passes. Of version 2's 92 older checks, 91 pass; one picture judgement fails for the test's own reason. In the emulator, record's up with no key starts a take by itself; the unit was not tried for that. Not driven in the emulator: a click under a playing tape or a MIDI clock, the click or the start with a recording with euclid switched off, and a start with a recording that no take follows.
- **Version 3 on a unit:** copied on and tried by hand on 2026-12-04, the report being that it works well. In the emulator the same day, the hung note it mends (a note that could stay on after a change of instrument) showed with version 2 in 10 of 10 tries and with version 3 in none.
- **Version 2 on a unit**, by remote control over USB (keys and knobs sent as MIDI, the unit's log, a webcam on the screen), 2026-12-02, open-field 0.33 (base 51): the page, keys and knobs, patterns, mutes, assigning a note and the restart passed.
- **Version 1 on a unit**, by remote control on 2026-11-29, open-field 0.31 (base 49): 35 checks passed, none failed; and by hand on 2026-12-01.
- **Not judged on a unit:** whether the small marks on the page read on the panel, a dense 32-step ring, and what the page costs a frame.

## Install

Tick it on open-field's install page once it is listed there, or copy `euclid.pack` into the unit's `packs` folder in disk mode and restart.

If the unit does not start with it, hold the **help** key while switching on: it then starts with no packs, and you can delete the file in disk mode.

## Limits

- Only the current instrument plays its lanes: the synth's are silent while the drum is current, and the reverse.
- The lanes lock to the tape's beat only when the tape starts. Switched on mid-bar, a 1/4 or 1/2 lane can sit off the beat until you stop and play the tape (the blue knob's restart lands on euclid's own beat, which is the tape's only after a tape start).
- Which drum sound each pad note plays depends on the kit. On the remote run of 2026-11-29, one default lane (PAD 3) was silent on that kit.
- Notes are absolute: the octave keys do not move them.
- The synth has six voices; the lanes share them with your playing.
- Stop and start: the take's start needs euclid switched on and the tape standing when record goes down. During an overdub on a playing tape the keys sound as usual and the lanes stay stopped. Stopped is not kept over a power-off.
- While no tick comes (a sound loading, an external MIDI clock stopped), every key pressed with record held on a stopped euclid is taken. Under an external MIDI clock the tape counts as standing. Coming back to euclid's page with record still held disarms the start. The plain page euclid paints when its picture cannot be used shows `STOPPED` without the hint.
- The page's small marks are drawn for the unit's screen; whether they read on the panel is not judged.

## Files

| Path | What |
| --- | --- |
| `euclid.pack` | The pack, version 4, 59,960 bytes |
| `source/` | The recipe and the C++ and assembly sources |
| `manual.md` | The how-to-use manual |
| `docs/euclid.md` | The full guide |
| `changes.json` | What version 4 brings |
| `pictures/` | The pictures: six frames from the emulator running euclid 4 |
| `picture.png` | The tile picture the install page shows for the pack |
| `LICENSE` | MIT licence |

The comments in `source/` cite the project's own design notes (`DESIGN.md` and the like), which are not in this repository; "the owner" there means whoever owns the unit.

## Build

Copy `source/` into an open-field tree as `examples/euclid/`, then:

```bash
python -I tools/pack_build.py build3 --recipe examples/euclid/recipe.json --profile profiles/op1f-1.7.3.json --out out/euclid.pack
```

Built this way against open-field 0.31 (commit afed897), it comes out byte for byte as the file here.

The generated files are in `source/` already (`eu_tables.h` was made by a generator that is not in this repository). After a change to the recipe, make them again with `pack_build.py card` and `pack_build.py pictures` (`--recipe examples/euclid/recipe.json --out examples/euclid/euclid_card.s` and `examples/euclid/euclid_pictures.s`).

## Sources and thanks

Godfried Toussaint, "The Euclidean Algorithm Generates Traditional Musical Rhythms" (2005), for the rule and the names of the twelve rhythms.

Unofficial; not made, endorsed or supported by Teenage Engineering. MIT licence.
