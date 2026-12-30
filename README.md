# AXO-1

An axolotl plays dance music it makes up as it goes, on the M-VAVE FM-1. Dub, techno, psy-trance, drum & bass,
electro and ambient, composed and arranged live by the firmware. No samples of anyone's records, no loops to run out.

![The axolotl on the FM-1's screen](docs/hub.png)

- **[Play it in your browser](https://bwzuk.github.io/axo-1/).** It is the same code the FM-1 runs.
- **[Install it on your FM-1](https://bwzuk.github.io/axo-1/install/)** from Chrome or Edge, over the USB cable.
- **Download it:** the `.fwsc` file is with each [release](https://github.com/bwzuk/axo-1/releases).

> **It is young firmware, so make a backup first.** 2.6 is confirmed on a real FM-1, but only on one so far.

## The first minute

Switch it on and it plays: another world than last time, and one of the 200 tunes picked for it, the best of tens of
thousands. From there on it writes its own. Then:

| Do this | and |
| --- | --- |
| Turn **PRESETS** | another world, on the next bar |
| Turn **ALGORITHM** | a brand-new tune of this world, written while the last one played. Turn back for the ones you heard before, up to seven of them, each as you left it |
| Turn **SELECT** | a DJ filter: left takes the top off, right takes the bass out |
| Hold a **black key** | an effect, for as long as you hold it |
| Tap a **white key** | 1-9 a player in or out, 10-14 jump to a section, 15 hold here, 16 a random world |
| Press **OCT+** | one player changes its part. **OCT-** goes back |
| Hold **HOME** | help for the page you are on. HOME twice: everything back to automatic |

Black keys, left to right: echo throw, freeze, stutter, spinback, gate, kick out, snare roll, riser, crash, siren, critter.

## Picked tunes and new ones

While a tune plays, the FM-1 writes the next ones: a few dozen at a time, marked by the same critic that chose the picked
tunes, and only the best is played. The screen says NEW where a picked tune has its number. Hold a white key on the Tunes page
(SAVE) and the tune you hear is kept, new or picked. Knob 2 on that page chooses what it plays:

- **MIX**: a picked tune when it is switched on and when you change world, then brand-new ones. This is how it comes.
- **PICKED**: only the 200 in each world, shuffled.
- **FRESH**: brand-new tunes from the moment you switch it on.

Every time a tune starts it is arranged afresh, by its genre's rules: which way it reaches the first drop, crosses the middle
and gets to its peak, how long the sections are, and who joins halfway. With Journey on STAY (GLO, third press) one tune goes
round for ever, told another way each time.

## How it writes

Each world has its own way of making a tune, and a critic that throws most of them away.

| World | A tune is |
| --- | --- |
| Dub | a bassline with rests in it, one to three chords, a short melody that leaves the echo room |
| Techno | one root, one riff, and slow filters |
| Psy | a rolling bass on one note, a riff between the kicks and its answer |
| Drum & bass | a four-chord loop, a melody sung over it, a second part; the dark ones wub or growl |
| Electro | broken kicks with the bass on them, and a robot voice or a machine riff |
| Drift | slow chords, and long notes, or a loop that never lines up with the bar twice running |

The **arp** is the ninth player. It takes the chord apart, a note at a time, beside the lead: in most psy tunes, about six in
ten techno, half of electro and Drift, four in ten drum & bass and a quarter of dub. White key 9 brings it into any tune.

**The lead and the arp never keep still.** Their filters travel along a path a few bars long, with a quicker pulse on top, and the
sound slowly turns into another and back. MORPH and PRISM are sounds made for it.

## The pages

Press a page's button again for its next set of knobs. Hold the button for a second to give its knobs back to the
tune. 0 or AUTO means "as the tune wants it", so a knob always bends the tune you are hearing.

| Button | Page | Knobs | Again (and again) | White keys |
| --- | --- | --- | --- | --- |
| HOME | the axolotl | Energy, Evolve, Space, Colour | | see above |
| SEQ | Drums | Kit, Busy, Swing, Punch | Tune, Decay, Hats, Duck | 16 steps: in, accent, out. Black 1-4 pick the drum |
| LFO | Bass | Sound, Cutoff, Motion, Drive | Busy, Octave, Length, Glide | play it, in key |
| ENV | Chords | Sound, Cutoff, Length, Motion | Busy, Flavour, Width, Change | play a chord |
| EDIT | Lead | Sound, Cutoff, Reso, Decay | Busy, Octave, Human, Echo; Motion, Morph, Speed, Shape | play it, in key |
| ARP | Arp | Pattern, Speed, Octaves, Gate | Sound, Cutoff, Motion, Morph; Reso, Decay, Echo, Level | give it another chord |
| FX | Space | Echo, Time, Repeats, Reverb | Size, Dirt, Air, Critters | as HOME |
| SEL | Mix | Kick, Snare, Hats, Perc | Bass, Chords, Lead, Atmos; Arp, Echo, Reverb, Glue | as HOME; hold 1-9 to lock a part |
| GLO | Setup | Tempo, Key, Scale, Tuning | Glue, MIDI out, Lights, Clock in | as HOME |
| GLO, third press | Form | Length, Journey, Tension, Hold | | as HOME |
| SAVE | Tunes | what it wakes up with, what it plays | | tap to play, hold to save |

- **ALGORITHM on a player's page** writes that player a new part and leaves the others alone. On the Arp page
  it writes a new arpeggio.
- **REC on Bass, Chords or Lead:** play a line, press REC again, and the band keeps it, locked.
- **Evolve** (HOME) is how often it changes its mind; **lock** a part (Mix) and it never will.
- **Journey** (Form) is what follows a tune: STAY, TUNES (same world), WORLDS, WILD.
- **Wakes with** (Tunes): ANY TUNE or LAST SAVED. **Plays**: MIX, PICKED or FRESH, as above.

## Put it on your FM-1

**From the browser** (Chrome or Edge on a computer): open the [install page](https://bwzuk.github.io/axo-1/install/) and follow it.
If the cable or the power goes halfway, connect again and it carries on: a half-written AXO-1 is never started. If you have
presets of your own on the FM-1, back them up with M-Flasher first.

**With the desktop [M-Flasher](https://github.com/jvitkauskas/m-flasher)** (0.13.0 or newer), which also makes the backup. It works
through the chip's own download mode and reads back everything it wrote.

1. Charge the FM-1. Plug it straight into the computer with a USB **data** cable, not through a hub.
2. Put it in download mode. With m-bootloader: switch off, then **hold REC while switching on**. With M-VAVE's own
   bootloader: switch on as usual and press DOWNLOAD MODE in M-Flasher. If M-Flasher doesn't find it, stop here:
   this is also the way back, so it has to work first.
3. Check the summary (model FM-1, firmware check OK) and save a full backup.
4. Choose **FLASH FIRMWARE** and `axo-2.6.fwsc`. Not RESTORE BACKUP, not FLASH BOOTLOADER.
5. Review, then write. Don't unplug or switch off until it says **DONE - VERIFIED**.
6. Unplug, switch off, switch on. The axolotl should wave and the music start by itself.

**To go back:** hold REC while switching on (m-bootloader), then RESTORE BACKUP in M-Flasher. The boot area is not part of
AXO-1's install, so REC works whatever state AXO-1 is in. Without a backup, the install page can put M-VAVE's version 15 back.

**Your stock presets:** AXO-1 does not use them. On the stock flash image checked, the areas AXO-1 saves in
(0x97000-0xDAFFF, 0xDC000, 0xFC000) were empty, but the area update installers use as scratch space (from 0xE0000)
held user presets. Restoring the backup brings them back; without a backup, count them as lost.

**Songs saved in another firmware:** AXO-1 can't open them. It keeps its own 16 tunes in the same part of the memory
(0x97000-0xDAFFF), so saving in AXO-1 can overwrite them. Make a backup first if you want them back. Sets stored by
DUB-1 are left alone until AXO-1 needs their room. DUB-1 in turn uses AXO-1's place 1 for its own work: keep a tune you
don't want to lose in another place if you switch between the two.

**If something is off**
- *Crackles:* AXO-1 thins its sound in three steps as the chip fills up. If it still crackles, turn Reverb and Air down.
- *A button or knob does the wrong thing:* hold OCT- and OCT+ while switching on, and follow the calibration.
- *Update mode:* hold OCT- and OCT+ for five seconds.
- *It crashes while starting:* after two tries it starts in a silent safe mode that can still be updated over USB.
- *Black screen, nothing answers:* with m-bootloader, hold REC while switching on; M-Flasher then finds it. Restore the backup.

## MIDI

Notes: channel 1 (and the rest) lead, 2 bass, 4 chords, 5 the arp's chord. CC 1 is the filter, CC 20-83 the knobs of Home,
Drums, Bass, Chords, Lead, Space, Form, Mix and Setup in that order, 84-95 the arp's, 96-99 the lead's movement. It
follows clock, start and stop (Setup: Clock in), and sends its own notes if you switch MIDI out on.

## Build it

Python 3 with numpy, scipy and Pillow, the JieLi pi32v2 toolchain (`JIELI_TOOLCHAIN`), the AC79 SDK's three boot files
(`AC79_SDK`), and zig for the browser version (`ZIG`).

    python tools/build.py --release 2.6    # build/axo-2.6.fwsc, with its checks
    AXO_VERSION=2.6 sh tools/build_web.sh   # the browser version
    node tools/build_site.mjs 2.6           # the website, in docs/
    node tools/build_page.mjs preview.html    # the player alone, in one file
    sh tests/run.sh                          # the whole app under random hands
    sh tests/run.sh nest                     # writing tunes while the sound interrupts anywhere
    sh tests/run.sh store                    # saved tunes where another firmware has saved, cutting the power
    node tests/gate.mjs                      # does the gate effect chop fast, and on the beat?
    node tests/new.mjs 3                     # are its new tunes as good as the picked ones? (world)
    node tests/fresh.mjs                     # is it something else at every switch-on?
    node tests/song.mjs 3 0 50               # does what is played keep the genre's rules? (world, from, to)
    python tests/check_package.py build/axo-2.6.fwsc build/axo.bin
    node tests/ota_fake.mjs                  # the installer against a pretend FM-1
    node tests/ota_real.mjs build/axo-2.6.fwsc older.fwsc   # and against the FM-1's own update code, cutting the power
    node tests/serve_fake.mjs                # the website on this computer, with a pretend FM-1

`firmware/src/dsp` is the music (`song.c` writes tunes and `arp.c` their arpeggios, by the rules in [GENRES.md](GENRES.md); `compose.c` has the worlds and
their arrangements, `fresh.c` writes and judges new tunes while
`play.c` performs, `axo.c` and `voices.c` make the sound, `best.h` lists the tunes `tools/pick.mjs` chose),
`firmware/src/app` the screen and the controls.

## Licence and thanks

AXO-1 stands on [Felucca](https://github.com/hugelton/Felucca) by Leo Kuroshita, and on [DUB-1](https://github.com/sbegueria/fm1-dub),
[X0X](https://github.com/charlesvestal/fm1-x0x) and [AMB-1](https://github.com/charlesvestal/fm1-amb), which grew from it. Thank you.

GPL-3.0-only (`LICENSE`): pass it on and the source goes with it. See [LICENSING.md](LICENSING.md).
AXO-1 is independent firmware, not made or supported by M-VAVE. Installing it is at your own risk.
