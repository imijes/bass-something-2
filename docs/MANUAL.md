# Bass Something 2

Bass Something 2 turns the M-VAVE FM-1 into a monosynth inspired by the Novation Bass Station II. It has two oscillators
and a sub, a ring modulator and noise. The filter is Classic (low, band or high pass at 24 or 12 dB) or Acid (a
diode ladder), with drive and distortion. It has a mod envelope, an amp envelope, two LFOs, the Bass Station II's 32
arp rhythms with its 32-step sequencer (four sequences) and 128 named patches, as many as a Bass Station II holds. Patches go to and from a Bass Station II editor as SysEx. Everything
shows on the FM-1's screen as a small Bass Station II front panel. MIDI comes in over USB, Bluetooth and TRS, and
goes out over USB and Bluetooth.

A second instrument plays beside the synth: [Drum Something 400](#s6), 13 drums with their own sequencer and songs. A third, [Piano Something 368X](#s7), is an electric piano; a fourth, [Organ Something B3](#s8), a tonewheel organ with its Leslie; [Space Something 201](#s9) is a tape echo and spring reverb that all four can send into, and [Mix Something 850](#s10) mixes them all: a channel each with its tone and reverb, pans, a kick duck, a mix bus and a limiter.

It's also a companion for Cyma Forma's RND Synth (firmware 1.4): it keeps 32 of its patches as seeds with their locks
(type, key, tracks), sends them back, and mixes its four tracks (see [RND Synth](#s13)).

![Bass Something 2's HOME page, animated: the name, the red P01 display and the whole Bass Station II panel; then FREQUENCY turned, the camera diving into the filter's knob and back out to HOME](img/screen-bass-home.gif "Bass Something 2 playing")
![Drum Something 400's HOME page, animated: the panel with its two red displays; then SEQ tapped, the patterns' page, and HOME again](img/screen-drum-home.gif "Drum Something 400")
![Piano Something 368X's HOME page, animated: chords played, their notes ringing as bars over the RMI Electra-piano's front panel; then ORGAN MODE turned on and off, the camera diving into the tone tablets and back out](img/screen-piano-home.gif "Piano Something 368X")
![Organ Something B3's HOME page, animated: a chord played on the B-3 console with its drawbars; then the 8' drawbar turned, the camera diving into it and back out to HOME](img/screen-organ-home.gif "Organ Something B3")
![Space Something 201's HOME page, animated: its name and mode above the whole RE-201 front panel; then REPEAT RATE turned, the camera diving into the knob and back out](img/screen-echo-home.gif "Space Something 201")
![Mix Something 850's HOME page, animated: a beat over MIDI moving the meters and the VU needle, the drums muted on their key and back, then FX: MIX REVERB, and back](img/screen-mix-home.gif "Mix Something 850")
![The RND Synth Companion, animated: GLO held, its splash; then an RND Synth patch arriving by SysEx and kept with SAVE, and its PRESET, PATCH and TRACKS pages](img/screen-rnd.gif "RND Synth Companion")

---

## Contents

1. Install
2. The screen
3. Playing
4. The sound
5. The arpeggiator and the sequencer
6. Drum Something 400
7. Piano Something 368X
8. Organ Something B3
9. Space Something 201
10. Mix Something 850
11. Patches and saving
12. SysEx: a Bass Station II editor
13. RND Synth
14. MIDI and audio
15. The screen reader
16. Troubleshooting
17. Credits

The instruments in the order HOME goes round them: the bass (sections 3 to 5), then [Drum Something 400](#s6), [Piano Something 368X](#s7), [Organ Something B3](#s8), [Space Something 201](#s9) and [Mix Something 850](#s10).

---

## 1. Install

**Try it first:** the emulator runs the same code in the browser, with sound. Play it with the mouse, a touch
screen or the computer keyboard.

**Install from the browser:** in Chrome or Edge, connect the FM-1 by USB, open the installer and press Install.
The browser asks once to allow MIDI: allow it. Don't unplug the cable while it writes.

**Install from a terminal:** `python3 tools/fm1_install.py bass-something-2-VERSION.fwsc`.

**On an iPhone or iPad, in RemoteFM1:** download `bass_something_2-VERSION.rfm1` from the release and put it in
RemoteFM1's firmware folder. It's the same firmware, running in the app as an instrument or an AUv3, with the panel,
the screen, sound and MIDI. There's no Bluetooth or USB host there, and the app keeps the saved patches and settings.

**Back to the stock firmware:** the installer's last section writes M-VAVE's own firmware back. An FM-1 that
doesn't start can be recovered too. For details, see felucca-bsp's `tools/fm1_rescue.sh`.

At power-on the screen shows BASS SOMETHING 2 in cyan, "Inspired by the Bass Station 2" under it, then the other instruments' lines scrolling up (the Drumtraks 400, the RMI
Electra-Piano 368X, the Hammond B-3, the Space Echo RE-201, the Acoustic 850), and an oscilloscope whose
wave morphs from sine to triangle to saw to a sweeping pulse. The firmware's version (such as v0.9.6) is in the bottom
right corner. v0.8 brought Piano Something 368X, Space Something 201, the motion recorder and PROX (`docs/RELEASE_v0.8.md`);
v0.8.1 brought Bluetooth headphones and speakers (`docs/RELEASE_v0.8.1.md`); v0.8.2 lets the drums and the piano part stop
apart (`docs/RELEASE_v0.8.2.md`); v0.9 brings Organ Something B3 (`docs/RELEASE_v0.9.md`); v0.9.1 fixes the screen reader's words (`docs/RELEASE_v0.9.1.md`); v0.9.2 adds velocity OFF (`docs/RELEASE_v0.9.2.md`); v0.9.3 fixes restoring and installing (`docs/RELEASE_v0.9.3.md`); v0.9.4 restoring with the organ's ROTOR NOISE on (`docs/RELEASE_v0.9.4.md`); v0.9.5 the bass's part of the drum patterns, CLOCK OUT on time and saves that keep the sound (`docs/RELEASE_v0.9.5.md`); v0.9.6 Mix Something 850 and screen mirroring (`docs/RELEASE_v0.9.6.md`).
It uses 512,768 B of the FM-1's flash, with about 69 KB free. Then the panel opens on the patch you last saved. The emulator shows the same splash when you
switch it on.

---

## 2. The screen

![Bass Something 2 while a key is held: the OSCILLATORS panel, its Mod Env depth turned, the key filled cyan on the keyboard](img/screen-playing.png "A key held, a knob turned")

The screen is a small Bass Station II front panel. Every page is drawn as one of its sections (MASTER, OSCILLATORS,
SUB OSC + MIXER, FILTERS, ENVELOPES, PORTA, LFOS, EFFECTS, ARPEGGIATOR, the sequencer, GLOBAL, and the mods): its cyan bar with
the section's name, its knobs, switches and red LEDs, the print white. The panel starts right under the tabs, and a
knob shows its value in a cyan label on it while it turns.

| Part | What it shows |
| --- | --- |
| Section tabs | FX, SEL, ENV, LFO, ARP, SEQ, EDIT and GLO, the buttons. The section you're in is lit in the panel's cyan, its name white; the others are grey. ARP and SEQ are written in cyan while they play. |
| Panel | The section: its knobs, switches, LEDs and print, where the Bass Station II has them. A knob's line turns cyan, and its value shows in a cyan label on it, for a moment as it turns. |
| Keys | The 27 keys, black above white. A held key fills cyan to its velocity, and white over that shows its pressure. A key whose note is held from MIDI in is all cyan. |
| Bottom lines | Top line: OCT, the octave. P01 to P32, the patch, with * while it has changes that aren't saved. The tempo in BPM, cyan while the arp or the sequencer plays (MIDI clock's while it's followed). AFX while AFX mode is on. VOL, MASTER's volume. Bottom line: the battery (three bars when full, the outline red when it's nearly empty, a cyan bolt while USB powers the FM-1, as it can't tell charging from not, grey until its first reading). BLE, lit while a computer or phone is connected over Bluetooth, and DEV, lit while a Bluetooth MIDI device is. Where the last MIDI message came from (USB, BLE or TRS) and its bytes. At the right, what plays the keys: ARP OFF, ARP and its mode (ARP UP), SEQ PLAY, or SEQ REC with the steps recorded so far (SEQ REC 5/32), cyan while it plays. |

### The pages

Each section button opens its section's page. Press it again for its next page, where it has more.

The knobs speed up as you turn them faster: a slow turn moves a value one step a click, for fine setting, and a quick
spin takes it from one end to the other in a turn or two. Switches and short lists always move one position a click.
GLOBAL KEYS' KNOBS sets how much they speed up, from FINE to COARSE.

| Button | Page | Again |
| --- | --- | --- |
| HOME | HOME: the whole Bass Station II panel, as the sound is set (the page after the splash). On HOME, a tap goes round the instruments and Space Something, the camera panning down to the next one's panel: Bass Something 2, Drum Something 400, Piano Something 368X, Organ Something B3, Space Something 201, Mix Something 850, and back. Held a second: the KEYBOARD LOCK, the keys (and the roll of lit keys in the footer) kept on the instrument they play now whatever mode you go to, LOCK and its name in the footer; held again lets go | |
| SEL | MASTER: the patch, picked, saved and sent | |
| ENV | ENVELOPES: Env Select (PRESET) and the four faders | TRIGGERING; then the group's mods (velocity, retriggering, fixed sustain) |
| LFO | PORTA and LFOS: the glide, both LFOs' waves and knobs, the Delay/Speed switch | the group's mods (keysync, Speed/Sync, slew) |
| FX | FILTERS | LFO 2 on the filters; then EFFECTS: distortion and Osc Filter Mod; then the group's mods (key tracking, the VCA limiter), AFTERTOUCH and WHEELS |
| ARP | ARPEGGIATOR: tempo, rhythm, mode, octaves, the On and Latch buttons (held a second: AFX mode) | the group's mods (Seq Retrig, swing), then back |
| SEQ | SEQ: the sequencer (held a second: AFX mode) | recording on or off (the arp's REC) |
| EDIT | OSCILLATORS: the pitch's view | the pulse width's view; then SUB OSC + MIXER, beside them on a Bass Station II. Held a second: [a random sound](#a-random-sound) |
| GLO | GLOBAL MIDI CHANNELS (held a second: the RND pages) | GLOBAL CC CHANNELS, then GLOBAL CONNECT, GLOBAL CLOCK, GLOBAL KEYS, GLOBAL AUDIO, GLOBAL DISPLAY, GLOBAL MOTION and GLOBAL DUMP |

SEL opens MASTER on every page except where it has a job of its own, printed
on the page: GLOBAL DUMP, the RND pages, and SEQ while the sequencer records.

The buttons' lights: SAVE is lit while there's something to save, ARP while the arp is on, SEQ while recording,
and PLAY while the sequencer plays. The other buttons glow dimly, so they can be found in the dark.

As each page opens, its controls are labelled for a moment with the FM-1 encoder or button that sets them: SELECT,
ALGO, PRESET and K1 to K4 in cyan, and buttons (SEL, FX, SAVE) in white. The labels go after the pop-up time (a second and a
half unless you change it on GLOBAL DISPLAY), or as soon as you turn a knob. When you turn a knob, its value shows in
the same cyan label, on the control it sets, for the same time.

Each page uses the encoders as they sit on the FM-1. The knobs go right to left: a page with one knob sets it with
K4, two with K3 and K4, three with K2 to K4. The switches go to the encoders beside the screen (MASTER at the top
left, SELECT beside it, PRESET under MASTER, ALGO under SELECT): one switch is on PRESET, two side by side on PRESET
and ALGO, two one over the other on SELECT and ALGO, and three where they lie on the page.

**Hints** (GLOBAL DISPLAY, K3) add a few words on what each control does: under the value as you turn a
knob ("Filter cutoff", "Fade-in time", "Note order"), and over the keys as you press a button ("Save the patch").
A section's button (ENV, LFO, FX, EDIT, ARP, SEQ, GLO) names the page its next tap opens, from the page you're on,
and what holding it does: on GLOBAL MIDI CHANNELS, "GLO tap: CC Channels, hold: RND Synth Companion"; on GLOBAL CLOCK, "GLO tap:
Keys, hold: RND Synth Companion"; on ARP, "ARP tap: Arp Mods, hold: AFX mode". They're on until you turn them off, and the FM-1 remembers the setting.

![Hints on the FILTERS: Frequency turned to 97, with Filter cutoff under its value](img/screen-hint.png "Hints: what a knob does")

![The FILTERS as the page opens: each switch and knob labelled with its encoder, SELECT, ALGO and PRESET on the switches, K1 to K4 on the knobs](img/screen-map.png "A page opening: its controls' encoders")

The keys light while their notes are held, whether you're playing them or they come in over MIDI. A note held below
the keys' reach lights OCT-, one above lights OCT+.

---

## 3. Playing

| Control | What it does |
| --- | --- |
| Keys | Play the voice, louder the harder they land. The last key pressed sounds, and the pitch glides to it if GLIDE is up. Each key also goes out as MIDI (see MIDI and audio). |
| OCT− · OCT+ | The octave, from −2 to +2. |
| SEL | MASTER, the patch page. On GLOBAL DUMP, the sound out as a SysEx dump instead; on the RND pages, their own (see RND Synth); on the SEQ page while the sequencer records, the step's legato (see SEQ). |
| MASTER | The volume. |
| REC | Recording on or off, from any page (see SEQ). On HOME it records the bass into the drum pattern instead (see [The bass's part](#the-bass-s-part)). On GLOBAL CONNECT it finds a Bluetooth MIDI device instead. |
| Hold EDIT | Held for a second: a random sound (see below), on every page. |
| Hold ARP or SEQ | Held for a second: AFX mode on or off. A shorter press opens the page as usual. |
| Hold GLO | Held for a second: the RND pages, for Cyma Forma's RND Synth; held again, back to GLOBAL. See RND Synth. |
| PLAY | Plays the sequence at its own key (the arp on, in PLAY), or stops it. On HOME it turns the bass's part of the pattern on or off instead. |
| SAVE | Saves the sound and the settings: press it, pick the patch with PRESET, press it again (see MASTER). |

The keys sense how hard they're played, with no change to the FM-1. The 20 lowest keys (F3 to C5) give velocity and
pressure; the top seven give velocity only. GLO KEYS' VELOCITY sets how the keys answer: SOFT (louder for a light
touch), NORMAL, HARD, or OFF (every key at the same velocity, 100, however it's played).

### A random sound

Hold EDIT for a second: the oscillators' waves, oscillator 2's tuning, the sync, the pitches' and pulse widths'
modulation, the widths, the filter (its type, frequency, resonance, overdrive and depths), the glide, the ring and the noise, both envelopes and both LFOs are set at
random, each within a musical range so the result plays as a sound rather than noise:

| Part | Kept to |
| --- | --- |
| Oscillator 2 | an octave, a fifth, a fourth or unison from oscillator 1, detuned ±12 cents at most; sync one time in five |
| Pitch modulation | rare: the mod envelope on a pitch about one time in seven, the LFO 1 vibrato one time in five and under half a semitone, at 4 to 7 Hz |
| Pulse widths | 20 to 80 %, LFO 2 on them ±30 at most |
| Filter | mostly low-pass (LP24, LP12; now and then BP12, HP12 or ACID), frequency 30 to 105, resonance up to 85, overdrive up to 70; the mod envelope mostly opens it; LFO 2 (0.3 to 8 Hz) on it, small, about two times in five |
| Ring and noise | each one time in five, ring up to 60, noise up to 30 |
| Glide | one time in four, short |
| Envelopes | the attack mostly at once; a decay, a sustain from about a third up, a release under a second or so; velocity never inverted |

The screen
says SOUND RANDOMIZED, and for a second a card over the panel shows the randomizer at work: four knobs whirl
and stop one by one, and the letters on its label tumble until they spell RANDOMIZE. Oscillator 1's tuning and the ranges, the mixer's other levels, the arp and the sequencer are
left as they were. Hold EDIT again for another, or press SAVE to keep
it.

### Motion recorder

Records your knob moves as a loop and plays them back, apart from the notes. It records the bass's filter
Frequency, Resonance, arp Rhythm and arp Octaves; on the Space Echo its INTENSITY, REPEAT RATE, INSTRUMENT VOLUME, MODE SELECTOR,
REVERB VOLUME, ECHO VOLUME, the bass, drum and piano sends, WOW and ECHO VOICE's seven knobs; on the organ its nine drawbars; on MIX HOME its knobs, mutes and solos (GLOBAL MOTION's LANES name each group); and on the drums each drum's VOLUME and TUNING and the roll key (which drum, how hard, when it starts and
stops). A roll the loop plays isn't recorded into the pattern, even in RECORD MODE; one you play is, as always. It records the
patterns you cue as the drums run, too, an improvised song: the loop cues them again at the same places, and cues the
pattern it began on in time for its top. Its cues wait while a song runs, or in RECORD MODE.

- **REC + OCT−** (hold REC, tap OCT− within a second): recording on. Turn the knob, then **REC + OCT−** again to stop.
  The first pass sets the loop's length, rounded up to whole bars (up to 16). Recording again overdubs: what you turn
  replaces what was there, the rest plays on.
- **REC + OCT+**: clears the moves of the instrument on screen (the bass's on its pages, the drums' on theirs, the
  echo's on its) and puts its knobs back where your hand left them; the others play on. The screen says BASS MOTION
  CLEARED, or EMPTY if it had none (the piano never has any).
- Both work on every page: the bass's, the drums', the piano's, the echo's and MIX HOME's.
- The loop runs on the clock the bass follows: MIDI clock if it's followed, else the drums while they run, else the
  arp or the sequencer. With nothing playing, it waits. Each time that clock starts, the loop starts from its top.
- Touching the knob while it plays takes it over until you let go.
- SAVE (the bass's or the drums'), and the echo's settings as they keep themselves, keep the knobs' own settings, not the loop's sweep. The loop is live only: switching off clears it.
- The combo leaves REC's own tap and hold, and the octave, alone.
- REC shows it in its own way: recording, it stays lit with a dark blink on each beat (a slow blink while it waits for
  a clock); a loop playing, a short flash at each bar and a double one at the loop's top. The bottom right of the
  screen says MOTION REC and the bar so far in red, MOTION WAIT, or MOTION and the bar playing of the loop's bars
  (MOTION 3/5) in cyan.

![GLOBAL MOTION: the motion recorder's mods](img/screen-glo-motion.png "GLO, after DISPLAY: MOTION")

**Motion mods (GLOBAL MOTION, GLO after DISPLAY).** A plate of the recorder's extras. Like the loop, they're live only:
switching off puts them back to AUTO, 1X, OFF and ALL.

| Control | What it does |
|---|---|
| SELECT, FOR | Whose loop LANES and CLEAR work on: ALL, BASS, DRUMS, ECHO, ORGAN or MIX. |
| ALGO, LANES | What of it records: ALL, or one part, for example the bass's FREQUENCY alone, the echo's INTENSITY alone, the drums' VOLUMES, TUNINGS, ROLL or PATTERNS, or MIX's LEVELS, PANS, TREBLES, BASSES, REVERB SENDS, MUTES or SOLOS. Other knobs you turn while recording aren't recorded, and their moves already in the loop are kept, so you can overdub one lane. With FOR on ALL, every lane records. |
| PRESET, CLEAR | Turned right: clears FOR's moves (all of them at ALL), as REC + OCT+ does on its pages. |
| K2, LENGTH | AUTO: the first pass sets the length, as above. 1, 2, 4, 8 or 16 BARS: the loop is that long from the start of recording. Turned with a loop in it: a shorter length cuts it, a longer one repeats its bars to fill it. |
| K3, SPEED | Plays the loop at HALF, 1X or DOUBLE the clock, for a slow sweep under a fast pattern. The loop carries on from where it was. |
| K4, SMOOTH | OFF: each move jumps, as recorded. 1 to 10: the knob glides from move to move, up to about 0.8 s at 10. The arp's Rhythm and Octaves and the echo's MODE SELECTOR always jump. |

The strip across the middle shows the loop's bars: each one's level is how many moves FOR's instrument has in it, the
bar playing is lit (underlined red while recording), and bars past the loop's end are grey. MEMORY, at the bottom left, is a
ladder of five LEDs showing how full the loop's room is (2,048 moves), with the percentage under it; its top LED is
red.

### AFX mode

Hold ARP or SEQ for a second to switch AFX mode on. The screen says AFX ON, and AFX stays lit at the bottom, left of VOL. Each
key then plays the sound with its own changes: oscillator 1's wave, the filter's cutoff, the decay of both envelopes
and the noise. For example, the lowest F is a dark, short sine, like a kick, and some keys add noise for snares and
hi-hats. Each key keeps its changes in any octave, and MIDI notes in play the key they'd be on the keyboard. The
patch itself doesn't change: switch AFX off (hold ARP or SEQ again) and the keys all play it as before. AFX is off each
time the FM-1 starts.

---

## 4. The sound

The signal goes: oscillators 1 and 2, the sub and noise → the mixer (or the ring modulator) → the filter, with its
drive in front (oscillator 2 moving its cutoff with Osc Filter Mod) → distortion → the amp envelope (the VCA) → the
limiter → MASTER. The mod envelope moves the pitches, the cutoff and the pulse
widths; LFO 1 the pitches, LFO 2 the cutoff and the pulse widths, as on a Bass Station II. Everything on these pages
belongs to the patch, and SAVE keeps it (but not the panels' switches that only pick what a knob sets: Osc Select, the
pulse width's switch, the mixer's).

The envelopes' times are the Bass Station II's: the attack from at once (0) through about 250 ms (64) to 5.5 s (127),
the decay through about 150 ms at the middle to 4.3 s, the release through about 360 ms at the middle to 10.5 s. A
depth of ±63 on an envelope or an LFO moves the cutoff over its whole range, or the pitch by 12 semitones.

Like an analog synth, the engine is never quite still. These behaviours are always on and have no controls:

- **Drift:** each oscillator's pitch wanders slowly by a cent or two, separately from the other one. Even at FINE 0
  the two oscillators beat gently against each other.
- **Free-running oscillators:** a new note doesn't restart the oscillators. Each attack begins somewhere different in
  the wave, so repeated notes vary a little, as they do on the Bass Station II.
- **Supply sag:** loud notes squash slightly, by about 1.5 dB at full velocity. Soft notes are unaffected.
- **Envelope curves:** attacks rise like a charging capacitor, fast at first and then easing into the top, so short
  attacks snap. Decays and releases fall the same way. The times on the knobs are unchanged.
- **Mixer warmth:** the oscillators, sub and noise are summed into a gentle, slightly lopsided saturation before the
  filter, even with DRIVE at 0. Loud peaks round off and stacked waves add a little grit and even harmonics.
- **Filter tolerance and heat:** like two analog units, every FM-1's cutoff sits slightly off the dial, by up to 1 %.
  A note held loud warms the filter over about half a minute, more with high resonance, and its cutoff drifts down by
  up to 2 %. It cools again over a minute or so once you stop.

### OSCILLATORS (EDIT)

![The OSCILLATORS panel, the pitch's view: Coarse, Fine, the Mod Env and LFO 1 depths (Pitch), the pulse width dimmed; Range and Waveform with their LEDs, Osc Select, Sync 1-2](img/screen-osc.png "EDIT: the OSCILLATORS")

The Bass Station II's Oscillators section, with its five knobs, the Range and Waveform LEDs, Osc Select, Sync 1-2 and
the pulse width's switch. The sub oscillator, beside them on a Bass Station II, is on SUB OSC + MIXER, EDIT's third page.
The section has two views, EDIT and EDIT again: the pitch's and the pulse width's. Each shows the whole section, the controls the
encoders don't set in that view dimmed.

Osc Select (SELECT, in both views) switches every knob, the Range and the Waveform between oscillator 1 and oscillator 2.

| Control | Setting |
| --- | --- |
| SELECT · OSC SELECT | Which oscillator the page sets, 1 or 2. It isn't saved with the patch. |
| ALGO · RANGE | The oscillator's footage: 16', 8' (the note played), 4' or 2', its LED lit. |
| PRESET · WAVE | Its wave: sine, triangle, saw, square or pulse, its LED lit. |
| K1 · COARSE | The tuning, −12 to +12 semitones. The sub oscillator follows oscillator 1's. |
| K2 · FINE | The fine tuning in cents, −100 to +100. A few cents apart, the two oscillators beat. |
| K3 · MOD ENV | The mod envelope's depth on the pitch, −63 to +63 (12 semitones at full). |
| K4 · LFO 1 | LFO 1's depth on the pitch, −63 to +63 (12 semitones at full). |

#### The pulse width's view (EDIT again)

![The OSCILLATORS panel, the pulse width's view: its knob, Sync 1-2 and the Mod Env / Manual / LFO 2 switch lit, the rest dimmed](img/screen-osc-pw.png "EDIT, again: the pulse width")

| Control | Setting |
| --- | --- |
| SELECT · OSC SELECT | Which oscillator, as on the pitch's view. |
| PRESET · SYNC | Sync 1-2: oscillator 2 hard-synced to oscillator 1, its LED lit. Sweep oscillator 2's Coarse or its Mod Env depth for the classic sync sound. |
| ALGO · PW SOURCE | The pulse width's switch, as on a Bass Station II: what the Pulse Width knob sets. Manual (the start) is the width, Mod Env the mod envelope's depth on it, LFO 2 LFO 2's. |
| K4 · PULSE WIDTH | Manual: the width, 5 to 95 %. Mod Env and LFO 2: their depth, −63 to +63 (±45 % at full). Each oscillator has its own three; the width counts when its wave is the pulse. |

### SUB OSC + MIXER (EDIT a third time)

![SUB OSC + MIXER as the Bass Station II's panel: the Sub Osc's octave and wave switches with their LEDs, then the MIXER: Osc 1, Osc 2, Sub Osc and the Ext / Ring / Noise switch with its knob](img/screen-fx.png "EDIT, a third time: the sub osc and the mixer")

The page is laid out as that part of the Bass Station II's panel: the end of the oscillators' section, the Sub Osc with
its octave and wave switches (a red LED at what each is set to), then the MIXER, its four knobs with the switch that
picks what the fourth one sets. It starts right under the tabs, with no row for the page's name, so a knob shows
its value in a cyan label on it while it turns.

| Control | Setting |
| --- | --- |
| SELECT · OCTAVE | The sub oscillator's octave, −1 or −2 below oscillator 1. |
| PRESET · SUBWAVE | The sub oscillator's wave: sine, narrow pulse or square. |
| ALGO · SUB | The sub's level, 0 to 127 (the mixer's Sub Osc knob). |
| K1 · OSC1 | Oscillator 1's level, 0 to 127. |
| K2 · OSC2 | Oscillator 2's level. |
| K3 · SOURCE | The mixer's switch: what K4 sets, Noise, Ring or Ext. It isn't saved with the patch, like the switch on a Bass Station II. |
| K4 · Noise, Ring or Ext | The level the switch picks: the noise or the ring modulator (both kept by the patch), or Ext: the computer's sound over USB, through the filter and the amp (see USB audio in [section 13](#s14)). Ext is saved with the patch. |

### FILTERS (FX)

![The FILTERS panel: the Type, Slope and Shape switches with their LEDs, Overdrive and Resonance, the Mod Env and LFO 2 depths bracketed to the big Frequency knob](img/screen-filter.png "FX: the FILTERS")

The Bass Station II's Filters section: the Type, Slope and Shape switches (Slope and Shape belong to the Classic
filter: the line from Classic joins them), Overdrive and Resonance, the Mod Env and LFO 2 depths bracketed to the big
Frequency knob. Two views: the filter's (FX) and LFO 2's on it (FX again). Key tracking, a setting on a Bass Station
II, is on the group's mods (FX a fourth time).

| Control | Setting |
| --- | --- |
| SELECT · TYPE | Classic: a ladder filter, low, band or high pass. Acid: a diode ladder's low pass, thinner, with its bass kept under the resonance, like a 303; its Slope and Shape go dark. Back to Classic, it's as it was. |
| ALGO · SLOPE | The Classic filter's slope: 12 or 24 dB an octave. |
| PRESET · SHAPE | The Classic filter's shape: low pass (LP), band pass (BP) or high pass (HP). |
| K1 · OVERDRIVE | Drive into the filter, 0 to 127. |
| K2 · MOD ENV DEPTH | How far the mod envelope moves the cutoff, −63 to +63 (its whole range at full). |
| K3 · RESONANCE | 0 to 127. Near the top the filter sings on its own, a clean sine at the cutoff. |
| K4 · FREQUENCY | The cutoff, 0 to 127: about 40 Hz to 17.8 kHz. |

#### LFO 2's view (FX again)

![The FILTERS panel, LFO 2's view: the LFO 2 depth lit, the rest dimmed](img/screen-filter-mod.png "FX, again: LFO 2 on the filters")

| Control | Setting |
| --- | --- |
| K4 · LFO 2 DEPTH | How far LFO 2 moves the cutoff, −63 to +63 (its whole range at full). |

### The mods

What Bass Something 2 has that a Bass Station II's panel doesn't, a setting there (its Function and On-Key settings)
or nothing at all, is on its own page: a plate screwed onto the panel, as a modification to a real one would be, brushed metal with Dymo-tape labels.
Each group has its mods as its last page, a press of its button after the others. Its knobs end at K4: two are on K3 and K4, three on K2 to K4.

![The ENV group's mods: a brushed plate, ENV MOD for the envelope Env Select picks, its Velocity, Retrigger, Count and Fixed Sus knobs](img/screen-env-mod.png "ENV, a third time: the envelopes' mods")

| Group | Page | Control | Setting |
| --- | --- | --- | --- |
| FX | FX MODS (fourth) | K3 · KEY TRACK | How far the cutoff follows the keys, 0 (not at all) to 7 (fully: an octave higher for each octave up). The cutoff is as set at C3. New patches start at 7, as on a Bass Station II. Patches saved before key tracking start at 0, so they sound as they did. |
| ENV | ENV MOD (third) | PRESET · ENV SELECT | Which envelope the plate sets (its title says): Amp Env, Mod Env, or Amp+Mod (both, the amp's shown). |
| ENV | | K1 · VELOCITY | How much a key's velocity sets it, −63 to +63. The amp envelope's: the volume, at +63 a soft note quiet and a hard one loud, at 0 every note as loud, below 0 reversed. The mod envelope's: its depths (on the pitches, the cutoff and the pulse widths), at +63 a hard note opening the filter further. |
| ENV | | K2 · RETRIGGER | On: the envelope starts again from its attack when its decay ends, a loop while the key is held. |
| ENV | | K3 · COUNT | How many times it retriggers: ENDLESS, or 1 to 16, then it stays in its sustain. |
| ENV | | K4 · FIXED SUS | Fixed-duration sustain, for drums: no decay, the sustain held for the Decay fader's time, then the release, whether the key is held or not. It overrides the retriggering. |
| LFO | LFO MOD (second) | PRESET · LFO | Which LFO the plate sets (its title says): LFO 1 or LFO 2. |
| LFO | | K2 · KEYSYNC | On: a note played on its own starts the LFO from its wave's start, so every note begins the same. |
| LFO | | K3 · SPEED/SYNC | Speed: its knob sets its speed. Sync: its knob sets a sync value instead, the LFO following the tempo. |
| LFO | | K4 · SLEW | 0 to 127: its edges softened, a square gliding from one level to the next (at the top, over about 2 s). |
| FX | | K4 · LIMITER | 0 (off) to 127: the Bass Station II's VCA limiter. The output's level held to a threshold that comes down as it goes up (to 24 dB under full), so a loud, resonant sound is kept in check: more compressed, and quieter. |
| FX | AFTERTOUCH (fifth) | K1 · FILTER | How far the keys' pressure moves the filter's frequency, −63 to +63 (below 0, it closes). At +63 full pressure opens it by half its range. Starts at +10, as on a Bass Station II's Init Patch. |
| FX | | K2 · LFO1 PITCH | How far pressure brings in LFO 1 on both oscillators' pitch (a vibrato at LFO 1's speed), on top of the patch's own LFO 1 depth: fine near 0, an octave at ±63. |
| FX | | K3 · LFO2 SPEED | How far pressure speeds LFO 2 up (or, below 0, slows it), up to 2 octaves of speed at ±63. |
| FX | | K4 · KEYS FROM | Whose keys' pressure moves it: BASS, BASS+PIANO, BASS+ORGAN or ALL. |
| FX | WHEELS (sixth) | PRESET · BEND | The pitch bend's range, −24 to +24 semitones (below 0, reversed), as the title shows. Starts at 12, as on a Bass Station II. |
| FX | | K1 · FILTER | How far the mod wheel moves the filter's frequency, −63 to +63. |
| FX | | K2 · LFO1 PITCH | How far the mod wheel brings in LFO 1 on both pitches (vibrato): fine near 0, an octave at ±63. Starts at +10, as on a Bass Station II's Init Patch. |
| FX | | K3 · LFO2 FILT | How far the mod wheel brings in LFO 2 on the filter's frequency. |
| FX | | K4 · OSC2 PITCH | How far the mod wheel bends oscillator 2 alone: an octave at ±63. |

New patches start with the amp's velocity at +63 and the mod's at 0, as the FM-1 always played. A Bass Station II
patch brings its own.

The ARP group's mods (SEQ RETRIG and SWING) are with the arpeggiator, in section 5.

### ENVELOPES (ENV)

![The ENVELOPES panel: Env Select at the left at Amp Env, then the Attack, Decay, Sustain and Release faders](img/screen-amp-env.png "ENV: the envelopes")

The Bass Station II's Envelopes section: Env Select and the four faders. Env Select picks which envelope the faders
set, as on a Bass Station II: Amp Env, Mod Env, or Amp+Mod Env, where a fader sets both envelopes to the same place
(and shows the amp's). It only picks what they set: the envelopes play as they are. It's on each of the section's
pages (the triggering and the mods set the envelope it picks too), PRESET moving it; ENV leaves it as it is, going on
to the section's other pages.

| Control | Setting |
| --- | --- |
| PRESET · ENV SELECT | Amp Env, Mod Env or Amp+Mod Env. |
| K1 to K4 | ATTACK, DECAY, SUSTAIN and RELEASE, 0 to 127. |

![The ENVELOPES panel at Mod Env with a key held](img/screen-env.png "Env Select at Mod Env")

Each stage moves on from where the last one got to, so a quick retrigger or an early release doesn't click. The
velocities, the retriggering and the fixed sustain are on the group's mods (ENV a third time). The mod envelope's depths are where a Bass Station II has them:
on the pitches on the OSCILLATORS, on the pulse widths on their view, on the cutoff on the FILTERS.

#### TRIGGERING (ENV again)

![The Triggering page: Env Select, its line to the Triggering switch, Autoglide, Single and Multi with their LEDs](img/screen-trig.png "ENV, again: the triggering")

The Bass Station II's Triggering switch, for the envelope Env Select picks (each envelope has its own, kept with the
patch; Amp+Mod sets both):

| Control | Setting |
| --- | --- |
| PRESET · ENV SELECT | Amp Env, Mod Env or Amp+Mod Env. |
| K4 · TRIGGER | Multi: every note starts the envelope again, legato or not. Single: a note played on its own starts it; a note played legato (another key still held) doesn't, the envelope going on. Autoglide: as Single, and the glide is on legato notes only, a note on its own going straight to its pitch (either envelope at Autoglide does this). With Multi and Single the glide is on every note. New patches start at Multi. |

The arp's and the sequencer's notes each start the envelopes as their own notes (the sequencer's legato steps don't).

### PORTA and LFOS (LFO)

![PORTA's Glide Time, then the LFOS: each LFO's wave LEDs and knob, its speed under it, the Delay/Speed switch between them](img/screen-lfo.png "LFO: porta and the LFOs")

The Bass Station II's Porta and LFOs sections, side by side as on its panel. Each LFO has its wave button (four LEDs:
triangle, falling saw, square, sample and hold; the lit one blinks with the LFO) and one knob, which the Delay/Speed
switch sets: its speed or its delay. Under each knob is what it sets now.

| Control | Setting |
| --- | --- |
| PRESET · GLIDE TIME | PORTA's portamento: 0 jumps to each note; 1 to 127 glides, from 3 ms to 2.5 s. |
| ALGO · DELAY/SPEED | The switch: Speed (down) or Delay (up), for both knobs. It only picks what they set: both settings are kept. |
| K1 · WAVE 1 | LFO 1's wave: triangle, saw (falling, as the Bass Station II's), square or S&H (a new random level each cycle). |
| K2 · LFO 1 | At Speed, its speed, 0 to 255 as the Bass Station II's (about 0.2 Hz to 190 Hz: 3 Hz at 52, 7.9 Hz at 75; shown in Hz); with Speed/Sync at Sync (the mods), its sync value instead, a cycle from 64 beats (64b) to a 32nd-note triplet (32t), as the Bass Station II's display shows them. At Delay, its fade-in from a note, 0 (none) to 127. |
| K3 · LFO 2 | The same for LFO 2. |
| K4 · WAVE 2 | LFO 2's wave, the same. |

Synced, an LFO follows the tempo, or MIDI clock when it's followed (GLOBAL CLOCK's SYNC). A note played on its own
starts the delay's fade-in and, with keysync, the wave from its start; a note played legato doesn't. New patches start
as the Bass Station II's INIT PATCH: LFO 1 at 75 (7.9 Hz), LFO 2 at 52 (3 Hz) with keysync.

As on a Bass Station II, where each LFO goes is fixed, and its depths are set where it goes: LFO 1 moves the
oscillators' pitches (the OSCILLATORS' LFO 1 depth, one for each oscillator), LFO 2 the cutoff (the FILTERS' LFO 2
depth) and the pulse widths (the pulse width's switch at LFO 2).

Patches saved before this version had each LFO on a destination of its own. They're converted: an LFO 1 on the
pitch is on both oscillators, one on oscillator 2 on that one, and an LFO 2 on the cutoff is on the filter. An LFO 1
on the cutoff, or an LFO 2 on the pitch, has no place on a Bass Station II and is set to 0. A sine LFO (Bass Station
II LFOs have none) becomes a triangle.

### EFFECTS (FX a third time)

![The EFFECTS panel: the Distortion and Osc Filter Mod knobs](img/screen-effects.png "FX, a third time: the effects")

The Bass Station II's Effects section.

| Control | Setting |
| --- | --- |
| K3 · DISTORTION | 0 (none) to 127, made up so it stays about as loud. As on a Bass Station II it comes before the VCA, so its character doesn't change as the amp envelope fades. |
| K4 · OSC FILTER MOD | 0 (off) to 127: oscillator 2 moves the filter's frequency directly, at audio rate, up to 3 octaves either way at full. What it does depends on everything about oscillator 2 (its range, pitch, wave, pulse width and modulation) but not its level in the mixer: try it while sweeping oscillator 2's tuning. |

---

## 5. The arpeggiator and the sequencer

As on the Bass Station II, the sequencer is part of the arpeggiator. The arp's MODE has the Bass Station II's eight
positions: six arp modes, then PLAY and REC for the sequencer. Both play in the arp's RHYTHM, at its TEMPO and SWING,
or to MIDI clock when it comes in (see GLO CLOCK's SYNC).

### ARP

![The ARPEGGIATOR panel playing: TEMPO and RHYTHM, MODE with its eight positions around it, the OCTAVES switch with its four positions, ON's LED lit beside it over LEGATO, LATCH over REST](img/screen-arp.png "ARP")

Press ARP to open its page. As on the Bass Station II's panel, the arp has its On and Latch buttons: turn PRESET up
to switch it on (the LED beside ON lights, and so does ARP), down to switch it off. While it's on, the notes you hold are played one
at a time over the octaves you set and in the rhythm you pick. It holds up to 16 notes, from the keys and from MIDI
in.

| Control | Setting |
| --- | --- |
| PRESET · ON | The arp on (turn up) or off (turn down). While the sequencer records, it's LEGATO instead (see SEQ). |
| ALGO · LATCH | Turn up for on (the LED beside LATCH lights): the notes keep playing after you let go, until you play a new chord, which replaces them. With the arp off, LATCH is the Bass Station II's key hold: the last note you played keeps sounding until you play another. While the sequencer records, it's REST instead. |
| K1 · TEMPO | 40 to 240 BPM. While MIDI clock is followed (GLO CLOCK's SYNC), the knob shows the clock's tempo, labelled MIDI CLOCK (dashes until it's measured), and turning it changes nothing. The patch keeps its own tempo for when the clock stops. |
| K2 · RHYTHM | The Bass Station II's 32 arp rhythms. Each is two bars of 16ths with rests and held notes. Rhythm 1 is two bars of quarter notes, and 32 plays every 16th. |
| K3 · MODE (ARP MODE) | UP, DOWN, UP/DN (the top and bottom notes once each), UP/DN2 (twice each), PLAYED (in the order played), RANDOM, PLAY (the sequencer plays) or REC (the sequencer records), named around the knob as on the panel. |
| K4 · OCTAVES | A four-position switch, 1 to 4 octaves, its positions on its left as on the panel. In PLAY and REC it's SEQ instead: which of the four sequences, as on the Bass Station II's switch. |

Press ARP again for the group's mods, two Bass Station II settings that aren't on its panel, and once more to come
back.

![ARP MODS: a brushed plate with the SEQ RETRIG and SWING knobs](img/screen-arp-mod.png "ARP again: the arp's mods")

| Control | Setting |
| --- | --- |
| K3 · SEQ RETRIG | ON: the arp's notes, or the sequence, start again from the first every two bars, at the start of the rhythm. OFF: they run on across it. |
| K4 · SWING (ARP SWING) | 3 to 97 %. 50 is straight. Above it, the first 16th of each pair is longer and the second shorter. Below it, the reverse. |

### SEQ

![The SEQUENCER plate playing: SEQ 1, LEN 8, STEP 1 over the rhythm's lights and the 32 steps' bars, the step playing marked, then the cursor's note, LEGATO, GATE and RHYTHM](img/screen-seq.png "SEQ")

The sequencer plays a recorded sequence of up to 32 steps. Each step is a note or a rest, and a note can be legato.
The steps have no length of their own: **the arp's rhythm gives the timing**. Each note in the rhythm plays the next
step, its held 16ths hold the step on, and its rests are silent. The same sequence sounds different on every
rhythm, and SWING swings it.

Four sequences are kept, as on the Bass Station II. OCTAVES picks one in PLAY and REC (SEQ on this page does the
same). Each patch also holds a copy of the one it was saved with, so a patch brings its sequence back with it.

**Playing it:** with the arp on and in PLAY, hold a key. The sequence plays transposed from its first note, so the
key of that note plays it as it was recorded and each key above or below moves it by that many semitones. With
LATCH it plays on after you let go, and a new key transposes it. **PLAY** does this in one press: it switches the
arp on in PLAY and plays the sequence at its own key, and PLAY again stops it (and switches the arp off). A key
pressed while it plays transposes it.

**The length and the rhythm:** a sequence is as long as the number of steps recorded, and a rhythm is 8 to 32 notes
long, so they often differ. With SEQ RETRIG ON, the sequence starts again from its first step every two bars, even if it
hasn't finished. With SEQ RETRIG OFF, it plays all the way through and wraps around the rhythm. An 8-step sequence on a
16-note rhythm plays twice in the two bars. That's how a short sequence fills a longer pattern, as on the Bass
Station II: the sequencer has no empty steps to fill.

**Recording:** press REC on any page, or SEQ again on the SEQ page (MODE goes to REC, and SEQ and REC light). The
bottom line's SEQ REC counts the steps recorded so far (SEQ REC 0/32 until the first note). The first note you play
starts a new sequence from step 1. Each key, or each note from MIDI in, is the next step, and the screen shows it
(STEP 3 G3). The keys play the voice as you go.

| Button | While recording |
| --- | --- |
| FX on the SEQ page, or ALGO turned up on the ARP page | A rest (the Bass Station II's REST). |
| SEL on the SEQ page, or PRESET turned up on the ARP page | Makes the step just recorded legato (the Bass Station II's LEGATO). That note is held into the next one, which plays without a new attack. The same note on both sides makes a tie: one note held over both steps. Again cancels it. A rest can't be tied. |

Recording stops at 32 steps (SEQ FULL). Press REC, or SEQ on the SEQ page, again to stop: MODE goes to PLAY. Leaving REC before playing a note
keeps the sequence as it was.

| Control | Setting |
| --- | --- |
| PRESET · SEQ (SEQUENCE) | Which of the four sequences: turning it loads that one into the patch. |
| SELECT · LENGTH (SEQ LENGTH) | The steps that play, 0 to 32. Lengthen it and the steps after the old length come back as they were last recorded (rests on a new sequence). |
| ALGO · STEP | The cursor: which step K1 and K2 edit (white in the picture). |
| K1 · NOTE | The step's note, from REST up through the notes. |
| K2 · LEGATO | The step's legato, ON or OFF. |
| K3 · GATE | How long each note sounds, 5 to 100 % of its 16th (an FM-1 extra; the arp's notes too). |
| K4 · RHYTHM | The arp's rhythm, the same as ARP's K2: the sequence plays in it. (TEMPO is on the ARP page.) |

The plate's display shows the rhythm as a row of lights over the 32 steps: a lit light is a 16th that plays a note.
Under it each step is a bar, its height the note's pitch, a legato note joined to the next. A mark under the bars
shows the step playing, and the cursor's step is white. Steps past the length are dark.

**The sequences are kept by themselves:** two seconds after you last change one, once the FM-1 is quiet, the four
sequences and the patch's copy are written to memory (with which of the four it plays, the gate, the tempo and the
swing), so they're still there after power-off without SAVE. Turning PRESET to another patch keeps them first. The
rest of the sound still needs SAVE.

Writing to the FM-1's memory stops the sound for a moment, so it waits for silence: the sequencer stopped, the arp
with no notes, no key held and the last note faded out, for half a second. Change TEMPO while the sequence plays and
it's kept when you stop it. Switch off while it's still playing and those changes are lost: stop first. SAVE and
turning PRESET write at once, so pressing SAVE mid-performance gives a short gap.

---

## 6. Drum Something 400

Drum Something 400 is a second instrument on the FM-1, inspired by the Sequential Circuits Drumtraks: 13 drums on six channels, 99
patterns and 99 songs. It plays beside the synth, on the same output, with its own MIDI channels. Its sounds are
synthesized for this firmware and stored as 8-bit tables that play faster or slower as you tune them, so the firmware
contains no samples of the original.

![Drum Something 400's HOME page: the panel, with two red displays above the keypad and the drums' buttons along the bottom](img/screen-drum-home.png "HOME, tapped on HOME")

Tap HOME on HOME to go round the instruments: Bass Something 2, Drum Something 400, Piano Something 368X (see [Piano Something 368X](#s7)), Space Something 201 (see [Space Something 201](#s9)), and back. From any other page, hold it for a second. In Drum Something 400, every button
does a drum job, listed below, and the keys play the drums.

### Its keys and channels

The drums start at the low C and go up the white keys. The first black key is ACCENT: hold it for an accented hit.

The lowest F is ROLL: hold it and the selected drum repeats at the rate set on the ROLL plate (SEQ, after COPY / APPEND TO). Tap another drum while holding to roll that one. ACCENT works when pressed before ROLL. While recording, the roll is recorded, on the pattern's Error Correct grid: at 1/96 every hit is kept, and a coarser grid keeps fewer. A hit on a spot where that drum already has one replaces it, so the pattern's hit count may not change.

| Channel | Keys and drums |
| --- | --- |
| 1 | C: Bass |
| 2 | D: Snare, E: Rim |
| 3 | F: Tom 1, G: Tom 2 |
| 4 | A: Crash, B: Ride |
| 5 | C: Closed Hat, D: Open Hat |
| 6 | E: Claps, F: Tambourine, top F#: Cowbell, top G: Cabasa |

A channel plays one drum at a time, as on the original: a hit cuts off whatever that channel is playing, so an Open Hat is
choked by a Closed Hat. Different channels sound together.

### Its controls

These do the same job on every drum page, unless the page says otherwise:

| Control | What it does |
| --- | --- |
| SELECT | MASTER: all the drums' level, under the FM-1's MASTER, so you can set the drums against the synth (every instrument's own volume is on SELECT) |
| K1 | TEMPO, one of the 91 tempos of the original |
| K2 | METRONOME: the click's level |
| K3 | VOLUME of the last drum you tapped, 0 to 15 |
| K4 | TUNING of the last drum you tapped, 0 to 15 |
| PRESET | The pattern or song number, or what the lit function picks |
| ALGO | The value of the lit function |

Tapping a drum selects it for K3 and K4. On HOME, those two knobs zoom in to the drum's Channel page and back out a second after you stop, unless KNOB ZOOM is OFF.

| Button | Tap | Again or held |
| --- | --- | --- |
| HOME | Drum Something 400's HOME | On HOME, a tap switches to the synth. Held a second elsewhere: the same |
| EDIT | The selected drum's Channel page | The next drum, moving page at each new channel |
| SEQ | The PATTERN page | The next pattern function |
| ARP | The SONG page | The next song function |
| ENV | The pattern's bars | Its time signature |
| FX | DRUM MODS | PATTERN INFO, then SONG INFO |
| GLO | GLOBAL MIDI CHANNELS | The other global pages (no DUMP). Held a second: the RND pages |
| SEL | ENTER: does what the lit function asks | |
| PLAY | Run or stop, on any page | |
| REC | Recording on or off, on any page | Held a second: Erase Instrument |
| OCT− and OCT+ | A slower or a faster tempo | Both held, stopped: the memory left, as a percentage |
| SAVE | Saves the drums, once they're stopped | |

A Channel page gives the whole panel to the channel, with no header. Turning PRESET, ALGO, SELECT, K1 or K2 drops the header down with its two displays, showing the value; it goes back up a second after the last turn. K1 shows as C and K2 as U, then the number. K3 and K4 show on the page's own dials.

![CHANNEL 2: the Per Instrument section with Volume and Tuning, and the channel's box with its Snare and Rim](img/screen-drum-channel.png "CHANNEL 2 (EDIT)")

### Recording a pattern

1. Press SEQ and turn PRESET to an empty pattern (00 to 98). A new pattern is one bar of 4/4. To change that, press ENV and turn ALGO for the bars; press ENV again for the time signature (PRESET the beats, ALGO the note).
2. Press REC, then PLAY. The click plays on each beat.
3. Play the keys. Each hit joins the loop and is heard from the next pass.
4. Press REC to stop recording while the pattern plays on, or PLAY to stop it all.
5. Press SAVE. Anything not saved is gone at the next restart.

Hits land where you played them. To pull them to a grid, set Error Correct, from 1/2 down to 1/48; 1/96, the default, leaves them as played.

To take a drum out, hold REC for a second: REC pulses twice each beat and the keys go silent. Hold a drum's key as the loop passes and its hits are erased. Tap REC to go back to recording.

A pattern with hits can't change its length: erase it first, or make it longer with COPY / APPEND.

To lock a drum's level and tuning into a pattern, press REC while stopped and tap the drum's key. Its hits then keep that Volume and Tuning. Other drums follow their knobs as they play.

![The PATTERN page: its functions in a list, the lit one shown by its LED](img/screen-drum-pattern.png "PATTERN (SEQ)")

SEQ steps through the page's list:

| Function | Turn | SEL |
| --- | --- | --- |
| PATTERN # | PRESET: the pattern. While one runs, the next one, which starts when this one ends. Pattern 99 is always empty, so cueing it stops at the end | |
| RECORD MODE | | |
| ERASE INSTRUMENT | | |
| ERROR CORRECT | ALGO: the grid | |
| SWING % | ALGO: 50 to 70 %, in patterns counted in quarter notes, whenever you like, even running or recording | |
| TIME SIGNATURE | PRESET the beats, ALGO the note. Empty patterns only | |
| # OF MEASURES | ALGO: the bars. Empty patterns only | |
| ERASE PATTERN | ALGO: which | Erases it, back to one bar of 4/4 |
| COPY / APPEND TO | ALGO: where to, starting on this pattern | On an empty pattern, a copy with its settings. On one with hits, added after them, in its own settings. There's no undo. The hint says what happened: `Copied to 05`, `Added to 05`, or why not, `Nothing to copy`, `Memory full` or `Pattern too long` |
| ROLL | ALGO: the rate of the ROLL key: 1/2, 1/4, 1/4T, 1/8, 1/8T, 1/16 (the default), 1/16T, 1/32, 1/32T. Also while running. Stopped, like ERROR CORRECT, it arms recording: PLAY records | |

While a pattern runs, SEQ only moves between the number, the swing and Roll. While it records, SEQ goes round Record, Erase, Error Correct, Swing and Roll. PATTERN INFO (FX, three times) shows the pattern's settings, its hits and the memory left, shared by all the patterns: about 4,000 hits.

### Songs

A song plays a list of up to 100 steps, each a pattern, a volume change or a tempo change. There are 99 songs, 00 to 98.

![The SONG page: its functions in a list, with Build Mode's five under it](img/screen-drum-song.png "SONG (ARP)")

Press ARP and turn PRESET to pick a song. PLAY runs it. Press ARP again for ERASE SONG and COPY / APPEND TO, which work like the patterns', then BUILD MODE. A song copied onto an empty one brings its first tempo; added after another's steps, that song keeps its own. A song holds up to 99 steps, and a copy that wouldn't fit says `Song too long` and changes nothing.

To build one, press SEL on BUILD MODE, then:

1. Turn ALGO to a pattern and press SEL. It goes into this step and moves on to the next.
2. Repeat for each pattern. An empty pattern, such as 99, stops the song there; otherwise it plays round again.
3. Press SEL with no new value to leave Build Mode.

In Build Mode, PRESET moves through the steps and ARP goes round its functions:

| Function | What it does, with SEL |
| --- | --- |
| PATTERN # | The step's pattern. |
| VOL CHANGE | A step that changes the song's level, ALGO −15 to +15. |
| TEMPO CHANGE | A step that changes the tempo, ALGO −15 to +15 tempos. At step 00, ALGO sets the tempo the song starts at. |
| INSERT | A blank step here, to fill or leave. |
| DELETE | Takes this step out. |

Changes add up as the song loops. Stop a song before you build it. While it runs, PRESET cues the next song.

### With the synth

There is one clock. While a pattern runs, the synth's arp and sequencer follow the drums' tempo, without changing the patch's own tempo. FX opens DRUM MODS:

| Control | What it does |
| --- | --- |
| K3 · SWING LOCK | OFF (the default): each has its own swing. ON: the synth's 16ths follow the running pattern's swing |
| K4 · TRANSPORT | ON (the default): the drums' run and stop also start and stop the synth's arp or sequence, and the piano's part. OFF: each runs on its own: the drums' PLAY stops the drums alone while the piano's part plays on (again, they come back in on the beat), and the piano's PLAY starts and stops its part alone |

![DRUM MODS: the Swing Lock and Transport knobs on their plate](img/screen-drum-mods.png "DRUM MODS (FX)")

### The bass's part

Like the piano and the organ, the bass has its own part of each drum pattern. On the bass's HOME:

| Button | Tap | Held a second |
| --- | --- | --- |
| REC | Records the bass into the pattern playing (with the drums stopped, the pattern shown starts). Again: recording off | Erase: hold a key as the loop passes its notes, and they're gone |
| PLAY | The bass's part on or off, the drums playing on | Undo: the last pass you recorded notes in is taken back |
| SEQ | Opens SEQ, as on any page | Clears the pattern's bass part |

It records what the bass plays: your keys, and the arp's or the sequencer's notes as they play them, legato steps
included. The part plays them back as recorded, even with the arp off later. While the bass's part records, or has
notes in the pattern, TRANSPORT doesn't start the bass's sequence with the drums, so the two don't play over each
other. The part is saved with the drums' patterns, and in a backup. A backup from v0.9.4 or earlier still restores,
with the bass's parts empty.

The drums ring in the reverb every instrument shares. How much of them goes in is the drums' REVERB on MIX HOME, and the reverb itself (DECAY, TONE, INPUT TONE) is MIX REVERB, FX on MIX HOME: see [Mix Something 850](#s10). Each drum's own send into it stays as voiced.

### MIDI

Drum Something 400 is a MIDI device of its own. GLOBAL MIDI CHANNELS (GLO) sets its note channel (K2) and GLOBAL CC CHANNELS its CC channel (K2), both 10
by default.

| Control | What it does |
| --- | --- |
| K3 · DRUMS | The drums' note channel, in and out: ALL, OFF or 1 to 16. On the synth's channel, one note plays both. |
| ALGO · DRUMS CC | The channel for the drums' CCs: volume, tuning and the roll. |

Notes play each drum, and the keys and patterns send them too: Bass 36, Rim 37, Snare 38, Claps 39, Tom 1 41, Closed Hat 42, Tom 2 45, Open Hat 46, Crash 49, Ride 51, Tambourine 54, Cowbell 56, Cabasa 58. Velocity 120 and up is an accent.

CCs 33 to 37 and 39 to 46 set each drum's volume and 48 to 60 its tuning, in the order Bass, Snare, Rim, Tom 1, Tom 2, Crash, Ride, Closed Hat, Open Hat, Claps, Tambourine, Cowbell, Cabasa. MIDI Start and Stop run the drums.

The roll works over MIDI too, by CC on the drums' CC channel (not by a note): CC 66 at 64 and up is the ROLL key held, rolling the selected drum at velocity 100, and below 64 lets it go. A drum's note while it's held rolls that drum instead, at the note's velocity, as tapping a drum with ROLL held does. CC 67 sets the roll's rate across its list (0 is 1/2, 127 is 1/32T).

---

## 7. Piano Something 368X

The third instrument, Piano Something 368X, is inspired by the RMI Electra-piano 368X, the 1970s electronic piano with
its seven stop toggles: a piano, a harpsichord and a lute, each from its own tone generator per key, polyphonic (eight
notes at once here). Tap HOME on Drum Something 400's HOME to reach it. Its HOME has its name, the tone toggles down (with ORGAN MODE and
ACCENTER when down) and its stop strip down on the keys (the FM-1's keys are its keyboard); between them its notes as they
ring, each a bar over its key's place as tall as its level, a mark falling slowly from the most it reached.

**PIANO PRESETS** (SEL) shows the toggles' section whole, BASS and VOL beside it; turning a knob there dives in on
it, as on HOME. **PIANO PANEL** (SEL again; SEL there moves along the toggles) is the stop strip up close, BASS slider at the left, the toggles, VOL at the right:

| Control | What it does |
| --- | --- |
| PRESET, ALGO | The tone toggles, as the 368X's: PRESET moves the cursor (a cyan outline) along PIANO, PIANO PP, HARPSI, HARPSI PP, LUTE, ORGAN MODE and ACCENTER, either way, the panel sliding to it (SEL on PIANO PANEL moves it on too); ALGO turns that toggle on (right) or off (left). The same on HOME, PIANO PRESETS and PIANO PANEL. K2 and K3 also switch ORGAN MODE and ACCENTER. Any of them can be down at once, their sounds layered as the 368X layers them: PIANO with HARPSI is its "honky-tonk". PP is pianissimo, very soft: the same tone, about 14 dB down. |
| K1 · BASS | The bass boost, around 98 Hz: the middle is none, up boosts, down cuts. |
| K2 · ORGAN MODE | Notes hold while their keys do, with a slow fade, instead of a piano's decay. |
| K3 · ACCENTER | A thump at the start of each note, as the 368X's keying made it, under the harpsichord and lute voices (the low keys, to A#2, have their own). |
| SELECT · VOL | Its own volume, as every instrument's on SELECT. The FM-1's MASTER knob is the master over every instrument. |

On its HOME, PRESET and K1 to K4 do the same, the camera zooming in on the panel as they turn. It answers the
keys' touch (the 368X didn't): the softest note at about a third of the hardest, through GLO KEYS' Velocity
curve. The panel keeps itself with the GLO settings, so SAVE has nothing to do here.

It is a MIDI device of its own, as the drums are: its channels are on K3 of GLOBAL MIDI CHANNELS and GLOBAL CC CHANNELS, ROUTE is on
GLOBAL KEYS.

| Control | What it does |
| --- | --- |
| K3 · PIANO CC (GLOBAL CC CHANNELS) | The channel its CCs come in on, and the Space Echo's (section 14's numbers, its sends with them): OFF, 1 to 16 or ALL. 3 by default. |
| K3 · PIANO (GLOBAL MIDI CHANNELS) | The channel its notes come in on and its keys' notes go out on. 3 by default. |
| K4 · ROUTE (GLOBAL KEYS) | Notes from one instrument to the other, inside the FM-1: OFF, PIANO>BASS, BASS>PIANO or BOTH. |

Its CCs: 11 its volume (MIDI's Expression; 7 is the bass's), 64 the sustain pedal, 61 PIANO, 62 HARPSI, 63 LUTE, 65
ORGAN MODE and 68 ACCENTER (each down at 64 and up), 69 its BASS slider. PIANO PP and HARPSI PP have no CC.

PIANO>BASS sends its notes, from its keys and its channel, into the bass as if played on the bass's keys. With the
bass's ARP on, a chord on the piano becomes a bass arpeggio; without it the bass, being mono, plays one note of the
chord. BASS>PIANO plays what the bass plays on the piano too: its keys, its MIDI channel, its arp and its sequencer. BOTH
does both, and can't loop: a routed note is never routed again or sent out over MIDI, and while the piano is playing
the bass, the bass sends nothing back.

### The piano's part

Each drum pattern (00 to 98) has a piano part beside its drums, played with it and saved with it.

| Button (piano pages) | Tap | Held a second |
| --- | --- | --- |
| REC | Records the piano into the pattern playing. With the drums stopped, the pattern shown on the drums' pages starts. Again: recording off | Erase: hold a key as the loop passes its notes, and they're gone. The keys stay silent while erasing; tap REC to record again |
| PLAY | The piano's part on or off, the drums playing on. With the drums stopped, they start with it; with TRANSPORT off (DRUM MODS), the part plays alone, and PLAY stops it | Undo: the last pass you recorded notes in is taken back |
| SAVE | Saves the drums' patterns and songs with the piano's parts (stopped only) | |
| SEQ | | Clears the pattern's piano part, whole (the pattern playing, or the one shown) |

Recording adds to what's there (overdub), on the pattern's Error Correct grid, its swing and length. The metronome
clicks while it records. In a song, recording follows the patterns as they change: a pattern that comes back in the
song takes both passes. A note still held as the pattern changes ends at its end. The sustain pedal (CC 64 on the
piano's CC channel) is recorded too. The part plays on the piano, out on its MIDI channel (GLOBAL MIDI CHANNELS), and through
ROUTE: with PIANO>BASS on, the part plays the bass as well. ERASE PATTERN and COPY PATTERN on the drums take the
piano's part with the drums'. The parts hold about 1,850 notes in all.

Its sound is synthesised, each key's tone and decay modelled on recordings of a real 368X; its tail is the reverb
all the instruments share (its REVERB on MIX HOME). LUTE is the harpsichord's tone through the 368X's lute filter (a low pass about 1.3 kHz),
its level set by ear, as is how much softer a PP toggle is: the recordings can't measure those.

---

## 8. Organ Something B3

![ORGAN HOME: a drawbar turned, the camera diving in on it and back](img/screen-organ-home.gif)

The fourth instrument, Organ Something B3, is a tonewheel organ inspired by the Hammond B-3 with its Leslie 122 speaker. Tap
HOME on Piano Something 368X's HOME to reach it; the FM-1's keys then play the organ. It's an instrument of its own: its
own volume (SELECT), its own send into the Space Echo (ECHO MODS' ORGAN SEND), its own MIDI channels, its own USB
audio channels, and its own part of each drum pattern. Its sound is made the way the organ makes it, nothing sampled,
and tuned against a reference B-3 recorded note by note:

- **The tonewheels:** 91 wheels, each a near-pure tone with its own pickup's colour, its 2nd harmonic and the faint
  crosstalk of the wheels beside it. A key plays the wheels nine drawbars pick for it, folded back at the top and
  bottom of the generator as the real wiring does. Two keys on one wheel add, as they do on the organ.
- **The key click:** a short burst as each key's contacts make and break.
- **Percussion:** the B-3's single trigger: the 2nd or 3rd harmonic strikes and dies away when a key is played with
  none held, and stays silent through legato playing. It plays on the upper manual's B set only, as on the organ, and
  while it's on the 1' drawbar is silent.
- **Vibrato and chorus:** the scanner, V1 to V3 (the pitch swept, deeper each step) and C1 to C3 (swept and dry
  together), each manual's vibrato on or off on its own.
- **The swell pedal:** the expression pedal (CC 11), with the real pedal's taper: closed, the lows fall away more
  than the highs. KEY SWELL lets the keys' pressure open it instead.
- **The Leslie:** a horn and a drum rotor, split at 800 Hz, each speeding up and slowing down at its own rate:
  chorale (slow), tremolo (fast), and the brake (stopped). Two microphones hear it in stereo, on headphones and USB;
  the speaker plays both together.
- **Noises and mojo:** the old organ's sounds (key thuds, hum, rotor noise, the clunk of the Leslie's switch), and its
  quirks, from a loose wheel to a tired motor.

**Two manuals.** The FM-1's keys play the upper manual at first; hold SEL to switch to the lower (and back). The
manual you play is the one the pages edit and the one shown in the header (UPPER B, LOWER A#). The lower manual also
listens on its own MIDI channel (GLOBAL MIDI CHANNELS' ALGO). Each manual has two sets of drawbars, picked as the
B-3's preset keys pick them: A# or B. EDIT held a second switches to the manual's other key; EDIT with OCT+ plays
A# and B together (each drawbar the more of the two), and EDIT with OCT− held is CANCEL, the manual silent while held.

**ORGAN HOME** shows the console from the player's seat: the header with the preset's number and name and what plays
(the manual and its key, the Leslie's speed, the vibrato, the percussion); under it the music rack's ledge, the
drawbars, all four sets and the pedals' two, pulled out as the sound has them (brown for the 16' and 5⅓', white for
the octaves and unisons, black for the rest, 0 to 8); the left cheek's vibrato knob and tabs, the right cheek's four
percussion tabs; and the manuals, the keys you play lit. Turning a drawbar's knob here dives into ORGAN DRAWBARS, as the
other HOMEs do, and back out after.

![ORGAN HOME](img/screen-organ-home.png)

| Control | What it does |
| --- | --- |
| SELECT | The organ's own volume, as every instrument's on SELECT. |
| ALGO | The 16' drawbar of the set the manual plays. |
| K1 to K4 | The 5⅓', 8', 4' and 2⅔' drawbars. |
| PRESET | The preset, here and on the organ's other pages (it plays at once; changes not saved to the one you leave are lost). |
| SEL | ORGAN DRAWBARS: the manual's drawbars up close, the same controls. SEL there: its other view, K1 to K4 the 2', 1⅗', 1⅓' and 1' drawbars; then the other manual's two views, then ORGAN NAME (PATCH NAME for the preset) and back. Held a second, on any organ page: the other manual. |

**ORGAN VIBRATO** (FX) is the console's left cheek up close: K1 the VOLUME tab (NORMAL, or SOFT: the organ 6 dB down),
K2 VIBRATO LOWER and K3 VIBRATO UPPER (each manual's vibrato on or off), K4 the VIBRATO AND CHORUS knob, round its
positions as the real knob is laid out: V1 C1 V2 C2 V3 C3. **ORGAN PERCUSSION** (ENV) is the right cheek: K1
PERCUSSION on or off, K2 its VOLUME (SOFT or NORMAL), K3 its DECAY (FAST or SLOW), K4 its HARMONIC SELECTOR (THIRD or
SECOND). It flips at one click: flick it while a chord rings to flutter between them.

**ORGAN LESLIE** (LFO) is the 122, its views round with LFO again; ALGO is its speed on each (SLOW, STOP, FAST):

| View | K1 | K2 | K3 | K4 |
| --- | --- | --- | --- | --- |
| CABINET (its louvres, the rotors through them) | WIDTH (the microphones' stereo) | DRIVE (the preamp, clean to growling) | CLICK (the key click) | VOLUME (the organ's) |
| ROTORS (turning) | The horn's slow speed | The horn's fast speed | The drum's slow speed | The drum's fast speed |
| HORN ROTOR, LOW ROTOR (the speed control's trimmers) | RISE (its speeding up) | FALL (its slowing down) | SLOW | FAST |
| AMP (the 122's amplifier) | DRIVE | KEY SWELL (off, or the keys' pressure working the swell) | SWELL REST (how open it sits with no pressure) | VOLUME |
| NOISES (for every preset) | KEY THUDS | HUM | ROTOR NOISE | CLUNKS |
| MOJO (the preset's) | | | MOJO (how much) | CHARACTER: LOOSE WHEELS, DIRTY CONTACTS, HUM + SAG, TIRED MOTOR, TUBE WARMTH, or a mix: ROAD CASE, CHURCH, JUKE JOINT, BARN FIND |

The buttons play the organ live, from any of its pages:

| Button | What it does |
| --- | --- |
| ARP | The Leslie, chorale or tremolo (ARP lit while fast). Held a second: the brake. |
| FX | Opens ORGAN VIBRATO (from HOME the camera dives in on the left cheek). FX again there: VIBRATO UPPER on or off (FX lit while on). |
| ENV | Opens ORGAN PERCUSSION (from HOME, in on the right cheek). ENV again there: the percussion on or off (ENV lit while on). |
| LFO | Opens ORGAN LESLIE. LFO again there: its next view. |
| EDIT | The vibrato or chorus on or off for the manual you play, from any page (EDIT lit while on). Held a second: the manual's other preset key, A# or B. |
| REC | Records the organ's part of the pattern, as the piano's: both manuals, each note on the manual it was played on. Held: erases the keys you hold as the loop passes them. |
| PLAY | Turns the part of the manual you play off and on, the other manual left as it is (PLAY lit while yours plays). Stopped, it starts the part with only your manual. Held a second: takes the last pass back, your manual's notes only. The drums' PLAY starts both manuals. |
| SEQ (held) | Clears your manual's notes from the pattern's part; the other manual's stay. |
| SAVE | As the bass's SAVE: ORGAN HOME's other view opens with the preset's number blinking; turn PRESET for another slot, then SAVE again to store the sound and its name there. Any other button lets it go. |

It has 32 presets. The first twelve are classic registrations, with the drawbars as organists write them, 16' first:
JAZZ (888000000, with the 3rd's percussion), FULL ORGAN (888888888), GOSPEL (888800000), BALLAD (008800000), SOUL
(886000000), BLUES (888600000), ROCK (888000000, driven hard), SHUFFLE (838000000), FLUTE (008000000), CLARINET
(008080800), PERC SECOND (808000000) and ORGAN LICKER (207736358). The rest start as INIT.

Its MIDI is its own: the upper manual on channel 4 by default (ORGAN, K4 on GLOBAL MIDI CHANNELS), the lower on its own
(ALGO there), its CCs on GLOBAL CC CHANNELS' K4: 12 to 20 the nine drawbars of the upper's sounding set, 21 the
percussion, 22 its THIRD, 23 SOFT, 24 FAST, 30 the vibrato, 25 its knob, 26 the drive, 28 the click, 29 the width,
31 MOJO, 9 CHARACTER (0 to 127 spread over the characters), 7 the volume; live, 1 (the mod wheel) the Leslie fast,
27 the brake, 11 the swell pedal. For an on or off, 64 and up is on.

If the FM-1 runs short of time, for example the bass, the piano, the organ and the drums all playing big chords at
once, it fades out the piano's quietest released notes first (never a note held by a key or the pedal), then, when
the organ's core is the one behind, thins the organ's quietest tonewheels (never under 36), rather than crackle. The
piano's voices are also made on whichever of the FM-1's two cores has more room, block by block. It says nothing;
GLO's CPU1 readout counts what it trimmed (see Global settings).

---

## 9. Space Something 201

Space Something 201 is a tape echo and spring reverb inspired by the Roland RE-201 Space Echo, the 1974 tape loop with
three playback heads and a three-spring reverb tank. It isn't an instrument: the synth, the drums and the electric piano
each send into it, and it comes back on MIX HOME's MASTER SPACE. Tap HOME on Organ Something B3's HOME to reach it; the keys go
on playing the electric piano there. Its HOME has its name, the mode (which heads, and the spring) and the whole front
panel, its knobs as they're set, its VU meter and PEAK lamp live.

![Space Something 201's HOME page: its name and mode above the whole RE-201 front panel, the keys under it](img/screen-echo-home.png "Space Something 201")

How it works, as the RE-201 does:

- **The tape.** One loop, one record head, three playback heads. REPEAT RATE is the motor's speed: head 1 is 175 ms
  at its slowest and 60 ms at its fastest, heads 2 and 3 at 1.91 and 2.88 times that (up to about half a second). The
  motor takes a moment to reach a new speed, so turning REPEAT RATE while it repeats bends the pitch, as the tape does.
- **The repeats** come round through INTENSITY, saturated as tape is and a little darker each time (darker still at
  slow speeds). Past about 7 they build on themselves into a runaway that holds at the tape's limit. With more than
  one head playing (modes 4 and 8 to 11) the heads add up, so it runs away sooner.
- **BASS and TREBLE** shape the echo as you hear it, not the repeats in the loop, as on the RE-201.
- **The spring** (modes 5 to 12) is fed by the dry sends only: the echoes don't go into it. Mode 12, REVERB ONLY, is
  the spring alone, the tape stopped.

| Mode | Heads | Spring |
| --- | --- | --- |
| 1, 2, 3 | 1, 2, 3 | |
| 4 | 2 and 3 | |
| 5, 6, 7 | 1, 2, 3 | yes |
| 8 | 1 and 2 | yes |
| 9 | 2 and 3 | yes |
| 10 | 1 and 3 | yes |
| 11 | 1, 2 and 3 | yes |
| REVERB ONLY | none | yes |

SEL goes round its three panels. On HOME, PRESET and K1 to K4 set the same as on its panels, the camera diving in on
the knob as it turns.

| Page | Control | What it does |
| --- | --- | --- |
| HOME | SELECT · VOLUME | The echo's own volume: its echo and reverb together, as every instrument's on SELECT. On ECHO INPUT and ECHO PANEL too, and MASTER SPACE on MIX HOME |
| HOME | ALGO · INPUT | INSTRUMENT VOLUME, as on ECHO INPUT |
| HOME | PRESET · MODE | The MODE SELECTOR: 1 to 11 and REVERB ONLY |
| HOME | K1 · REPEAT RATE | The tape's speed: the time between repeats |
| HOME | K2 · INTENSITY | How much of the echo goes round again |
| HOME | K3 · ECHO VOLUME | The echo's level |
| HOME | K4 · REVERB VOLUME | The spring's level |
| ECHO INPUT | PRESET · MODE | As on HOME |
| ECHO INPUT | ALGO · INPUT | How hard the sends drive the tape (INSTRUMENT VOLUME on the RE-201). The VU meter shows it; PEAK lights near the tape's limit |
| ECHO PANEL | PRESET · BASS, ALGO · TREBLE | The echo's lows and highs, about 10 dB either way |
| ECHO PANEL | K1 to K4 | As on HOME |
| ECHO MODS | PRESET · TEMPO SYNC | REPEAT RATE picks a note at the tempo instead (an 8th, an 8th triplet, a 16th, a 16th triplet or a 32nd, slow to fast), halved or doubled to stay in the RE-201's range |
| ECHO MODS | K1 to K4 · BASS, DRUM, PIANO, ORGAN SEND | How much of each instrument goes into it. All are off at first. The same sends as MIX HOME's SPACE |
| ECHO SENDS | K1 to K4 · PRE or POST | Each send's switch (SEL after ECHO MODS): POST (the default) takes the instrument after its own volume, PRE before it, so the echo goes on as the instrument fades. PRE lights under ECHO MODS' sends too. A send MIX HOME mutes, or another channel's solo silences, stops |
| ECHO TAPE | K3 · PAN | The echo's return in the mix, left to right (SEL after ECHO SENDS) |
| ECHO TAPE | K4 · WOW | The tape's wobble, from none to a worn machine's; 13, the default, a well-kept one's |
| ECHO VOICE | SELECT · FEEDBACK | INTENSITY's loop gain, x0.5 to x1.5: where the repeats run away |
| ECHO VOICE | ALGO · MULTI-HEAD | The feedback again when two or three heads play (modes 4, 8 to 11), x0.5 to x1.5: below x1, a mode with more heads runs away no sooner than one head |
| ECHO VOICE | PRESET · SATURATION | Where the tape compresses, x0.25 (early, thick) to x4 (late, clean) |
| ECHO VOICE | K1 · WOW DEPTH, K2 · FLUTTER | The WOW mod's slow drift and its fast warble, each x0 to x2 |
| ECHO VOICE | K3 · SPRING DRIP | The spring's chirp, its dispersion: 0.30 (soft) to 0.90 (a sharp boing) |
| ECHO VOICE | K4 · SPRING DECAY | The spring's tail, 5 % shorter to 5 % longer a round trip (it can't run away) |

![ECHO PANEL: the right of the RE-201's panel up close, BASS, TREBLE and REVERB VOLUME over REPEAT RATE, INTENSITY and ECHO VOLUME](img/screen-echo-panel.png "ECHO PANEL")

**ECHO VOICE** (SEL after ECHO TAPE) voices the model to taste; every value at 64 (x1.00) is the sound as modelled.

Its knobs keep themselves with the GLO settings, so SAVE has nothing to do here, and MIDI CCs set them too (see
[Control changes](#control-changes)). Its sound is modelled on measurements of a software RE-201, AudioThing's Outer Space 2, and
on Roland's own service notes and owner's manual.

---

## 10. Mix Something 850

![Mix Something 850's HOME page, animated: a beat over MIDI moving the meters and the VU needle, the drums muted on their key and back, then FX: MIX REVERB, and back](img/screen-mix-home.gif "Mix Something 850")

Mix Something 850 is the mixer for all of it, its front panel inspired by the Acoustic 850 mixer and its mix bus by
the Bastl Bestie. It isn't an instrument: the bass, the drums, the piano and the organ each have a channel, the
Space Echo and the reverb come back on its master, and a limiter holds the whole mix under its ceiling. Tap HOME on
Space Something 201's HOME to reach it, and HOME again to go back to the bass. Its HOME shows the whole 850 front,
with the limiter's CEILING and its LIMIT lamp at the top right, and under them the output's meter: L over R, each
side's peak as it leaves the limiter (the USB line out's level; the FM-1's MASTER knob doesn't move it), 3 dB a LED from
-42 dB, green, then yellow from -12 dB to just under full scale. The red LED is a true over, at full scale: with the
ceiling under 0 dB it stays dark.

![MIX HOME: MIX SOMETHING 850 above the whole 850 front, CEILING -0.3 DB at the top right](img/screen-mix-home.png "Mix Something 850")

| Control | What it does |
| --- | --- |
| K1 to K4 | The bass's, the drums', the piano's and the organ's channel VOLUME: OFF, -12 dB at 32, 0 dB (unity) at noon, up to +20 dB, which drives the mix bus harder. The camera dives in on MIX CHANNELS as it turns |
| PRESET · MASTER SPACE | The Space Echo's return (its own volume, SELECT on the echo's pages). The camera dives in on MIX MASTER |
| ALGO · MASTER REVERB | The reverb's return, from off to about twice the default (64) |
| F3, G3, A3, B3, C4, D4 | Mute the bass, the drums, the piano, the organ, the echo and the reverb; again: on. A key is lit while what it mutes plays |
| F4 to D5 (an octave up) | Solo them, the same order: only the soloed ones play. Lit while soloed. Muted or silenced by another instrument's solo, an instrument's sends into the echo and the reverb stop too; soloing only the echo or the reverb leaves the sends on, so you hear the effect alone |
| SEL | Its views in turn (below) |
| FX | MIX REVERB; again, back to where you were |
| PLAY | The drums' RUN/STOP, as on their own pages; it pulses with the beat while they run |
| REC + OCT−, REC + OCT+ | The motion recorder: MIX HOME's knobs, mutes and solos (see Motion recorder) |
| HOME held | The KEYBOARD LOCK keeps the keys on MIX: its mutes and solos from any page, their keys lit |

The FM-1's MASTER knob comes after the mix and sets only the headphones and the speaker: the USB audio's master is the
mix at full level, a line out. The mix's settings keep themselves with the GLO settings (SAVE has nothing to do here).

**SEL** goes round MIX CHANNELS' four views, MIX MODS' four, then MIX MASTER. Each view lights its column, K1 to K4
the bass, the drums, the piano and the organ in it, and PRESET and ALGO stay MASTER SPACE and MASTER REVERB.

![MIX CHANNELS: four channel rows, each with VOLUME, TREBLE, BASS and REVERB knobs and its IN/OUT rocker](img/screen-mix-channels.png "MIX CHANNELS (SEL)")

| View | K1 to K4 |
| --- | --- |
| VOLUME | Each channel's VOLUME, as on HOME. The IN/OUT rocker beside each row shows it playing, or OUT while it's muted or silenced by a solo |
| TREBLE | A shelf above about 5 kHz, -15 to +15 dB, flat at noon |
| BASS | A shelf below about 100 Hz, -15 to +15 dB, flat at noon |
| REVERB | How much of each channel goes into the reverb. The drums and the piano start at 64, the bass and the organ off |
| SPACE | How much of each goes into the Space Echo: the same sends as ECHO MODS' |
| PAN | Each channel's pan, L64 to R63, C in the middle |
| BEASTIE | The mix bus, a knob each, as labelled: K1 FEEDBACK, the mix fed back into itself (off at first; turned up it saturates, and near full it rings by itself, with nothing playing). K2 TONE, the feedback's colour, the pitch of its howl. K3 DRIVE, the bus's overdrive. K4 CEILING, the limiter's ceiling, 0.0 to -12.7 dB (-0.3 dB at first). FEEDBACK and DRIVE work all the time, even with nothing playing, so above 0 they take some of the FM-1's time: with a dense song (more so while the screen is mirrored), turn them down if it clicks |
| DUCK | The kick's duck: K1 the bass, K3 the piano, K4 the organ dip under each kick, deeper the harder it's hit, up to 30 dB (OFF at first). K2, on the drums' row, how fast they come back: 20 ms to 1 s (about 140 ms at first). The IN/OUT rocker beside each row shows it: IN while that channel ducks (the drums' row: while any does) |

![MIX MODS on its BEASTIE view: SPACE, PAN, BEASTIE and DUCK columns, FEEDBACK, TONE, DRIVE and CEILING taped under the BEASTIE knobs](img/screen-mix-mods.png "MIX MODS (SEL, six times)")

**MIX MASTER** is the master section up close: its VU meter shows how much the limiter takes off, and the LIMIT lamp
lights while it does. PRESET is MASTER SPACE and ALGO MASTER REVERB; K1 to K4 set nothing here.

![MIX MASTER: the VU meter, the LIMIT lamp, MASTER SPACE and MASTER REVERB](img/screen-mix-master.png "MIX MASTER (SEL, nine times)")

**MIX REVERB** (FX) is the reverb every instrument shares. K1 picks its TYPE; K2 to K4 are that type's own, each
type keeping its settings, each knob 64 as voiced. Its level is MASTER REVERB for every type.

| TYPE | K2 | K3 | K4 |
| --- | --- | --- | --- |
| ROOM (the default) | DECAY: 0.11 to 1.74 s (0.45) | TONE: the tail's brightness | INPUT TONE: how bright the sound goes in |
| PLATE: bright and dense | DECAY: 0.45 to 7 s (1.8) | DAMPING: higher is darker | PRE-DELAY: 0 to 100 ms (25) |
| HALL: big, its tail slowly moving | DECAY: 0.75 to 12 s (3) | SIZE: 50 to 100% (75) | PRE-DELAY: 0 to 100 ms (25) |
| CHAMBER: darker, with early reflections | DECAY: 0.3 to 4.8 s (1.2) | TONE | EARLY: the first reflections' level |
| GATED: the 80s drum burst, cut off | LENGTH: how long the gate holds, 60 to 600 ms (330) | TONE | DENSITY: how thick the burst is |

GATED opens on each hit and closes after its LENGTH: it suits drums best. To hear a type alone, solo the reverb (D5).

![MIX REVERB: the TYPE knob, then the type's three knobs on their plate](img/screen-mix-reverb.png "MIX REVERB (FX)")

---

## 11. Patches and saving

Bass Something 2 holds 128 patches, P01 to P99 and then 100 to 128 (the display has three digits, as a Bass Station
II's). Each patch is a complete sound: the settings of every control described in [section 4](#s4), plus the arp and
the sequence, and a name of up to 16 characters.

A new Bass Something 2 starts with 32 factory patches of its own in P01 to P32, each with the default sequence, and
the INIT patch, named INIT, in P33 to P128. Updating from a firmware with 32 patches keeps yours in P01 to P32 and
adds the INIT patches after them; until you name them, your 32 have no name. P01 to P10 are
basses, P11 to P20 leads, and P21 to P32 show off the rest of the voice:

| Patch | Name | What it shows |
|---|---|---|
| P01 | DUB PLATE | two saws and a loud sine sub under the 24 dB filter, swept slowly by LFO 2 |
| P02 | STATION BASS | the classic: two saws at 16', the square sub, a short filter envelope |
| P03 | ACID SLIDE | the Acid filter with high resonance; overlap the notes to slide |
| P04 | RUBBER PLUCK | a narrow pulse through the 12 dB filter, short and round |
| P05 | REESE TUNNEL | two detuned saws beating, the cutoff breathing slowly |
| P06 | FM GROWL | Osc Filter Mod: oscillator 2 moving the cutoff at audio rate |
| P07 | WOBBLE DUB | LFO 2 on the cutoff, synced to eighths of the tempo |
| P08 | SYNC PUNCH | hard sync, the mod envelope sweeping oscillator 2 down |
| P09 | GRIT BASS | squares and the sub through the drive and the distortion |
| P10 | BOOM 808 | a sine that drops into its note with a long decay: a tuned kick |
| P11 | BRIGHT SAWS | two open saws, glide on legato notes, delayed vibrato |
| P12 | SQUARE SOLO | a square with another an octave up, hollow and woody |
| P13 | SYNC SCREAMER | hard sync with the mod envelope on oscillator 2's pitch |
| P14 | PWM LEAD | two pulses, their widths swept by LFO 2 in opposite directions |
| P15 | ACID SCREAM | the Acid filter high and near self-oscillation, driven |
| P16 | FIFTH ELEMENT | oscillator 2 a fifth up: a power chord from each note |
| P17 | RING LEAD | ring modulation for a metallic edge |
| P18 | PORTA SINE | a soft sine and triangle that always glide, slowly |
| P19 | HOT WIRE | a saw and a pulse pushed hard through drive and distortion |
| P20 | BREATHY FLUTE | a triangle with noise, a slow attack and delayed vibrato |
| P21 | ARP PLUCKS | the arpeggiator up two octaves in rhythm 8: hold a chord |
| P22 | ARP RANDOMIZER | random notes over three octaves, latched, sample and hold on the cutoff |
| P23 | S&H COMPUTER | sample and hold on a resonant filter: 70s computer bleeps |
| P24 | SLOW SWEEP PAD | detuned saws, slow attack and release, the cutoff swept slowly |
| P25 | LASER ZAP | the mod envelope drops the pitch an octave into the note |
| P26 | RING BELLS | two oscillators ring-modulated a fifth apart, decaying like a bell |
| P27 | WINDY NOISE | noise through a resonant band pass that drifts: hold a key |
| P28 | STUTTER GATE | the envelopes retriggering: each note chopped |
| P29 | FM METAL | Osc Filter Mod at full with an odd interval: metallic clangs |
| P30 | HIGHPASS PLUCK | the high pass filter thinning a plucked saw |
| P31 | SIREN SWEEP | LFO 1 on both oscillators' pitches: a siren on every key |
| P32 | TALKING WAH | the band pass opening and closing on each note |

Updating the firmware keeps the patches you have. To get the factory ones back, send the factory bank,
`bs2/presets/factory.syx` in the source (see [SysEx](#s12)).

![The MASTER panel: the Volume, the red display showing P01, the Save and Patch buttons](img/screen-patch.png "SEL: the MASTER")

![HOME with a note held: the name, the patch display, the scope drawing the note's wave, and the whole Bass Station II panel above the keys](img/screen-home.png "HOME")

The HOME page (HOME) is the page Bass Something 2 starts on: the name, the patch in large red digits, a scope that draws
the synth's wave as it plays (two of its periods, standing still while a note is held, scaled so a quiet sound shows as
large as a loud one; a flat line in silence), and under them a Bass Station II's whole front panel, drawn to the scale of the keys
at the foot of the screen (they stand for its keys and its wheels together). Every knob, fader, switch and LED on it
shows the sound as it is set, and follows it as you change it on the other pages. PRESET picks the patch here, as on
MASTER. SELECT is the bass's own volume, as the MASTER page's Volume (every instrument's own volume is on SELECT). K1 sets the arp's Tempo, K2 the arp's Rhythm, K3 the filter's Resonance and K4 its Frequency: the panel zooms in to that knob on its
page (ARP or FILTERS) as you turn it, and back out to HOME a second after you stop. A section's button (FX, SEL, ENV, LFO, ARP, SEQ or EDIT) zooms in on that section of the
panel and opens its page; any button or knob on the way gets you there at once. HOME on that page does the reverse: the
panel appears up close on the section and zooms back out. GLOBAL DISPLAY's KNOB ZOOM OFF makes both changes straight away.

The MASTER page (SEL) is the Bass Station II's Master section: the Volume
(the bass's own volume, K1), the display with the patch in red, its dot lit while there are changes not
saved, the Org. Value arrows, the Save button and the Patch buttons.

The Org. Value arrows, right of the display, work as the Bass Station II's: after you change a control of the sound
(a knob, or a control change from MIDI), the LED beside one arrow lights to show which way to turn that control to
get back to the value saved in the patch. Neither lights when it's there, after SAVE, or after a patch change. They
follow the control changed last, on whichever page. The display shows that control's value (0 to 127, or -63 to
63) for a moment and a half after the change, then the patch number again.

| Control | What it does |
| --- | --- |
| SELECT | Volume: the bass's own volume, 0 to 127 (127, full, is the default). It's kept with the GLO settings, not the patch, like a mixer's fader: the drums have their own (their MASTER VOLUME) and the FM-1's MASTER knob is the master over everything. |
| PRESET | The Patch buttons: picks a patch, P01 to 128, and plays it at once; the button the way you turned lights. Changes you haven't saved to the patch you leave are lost. An arp or a sequence that is playing keeps playing, in the new sound. |
| SAVE | Stores the sound into a patch you pick, as on a Bass Station II (below). |

**PATCH NAME** (SEL again on the MASTER page; SEL once more goes back) is the patch's mod: a Bass Station II has no
way to name a patch on the synth, so its name is set here. The page shows the name's 16 letters with the cursor's lit.
K2 (CURSOR) moves the cursor, K3 (LETTER) changes the letter under it (a space, A to Z, a to z, 0 to 9, then
`- . , ' & + ! # / ( )`), and K4 (CLEAR) clears the name from the cursor to the end. The screen says the whole name as
it changes. The name is part of the sound: SAVE keeps it with the patch, and a patch change without SAVE leaves it as
it was. Names go out with SysEx dumps and come in with them.

**SAVE** works as a Bass Station II's, from every bass page but RND SEED (where it keeps the RND Synth's patch):

1. Press SAVE. The MASTER page opens with the display blinking the patch the sound goes to, the one you're on to
   begin with, and the screen says SAVE TO P01.
2. To keep it somewhere else, turn PRESET: the blinking number changes (SAVE TO P32), but the sound you're playing
   stays as it is, edits and all.
3. Press SAVE again. The sound and its name go into that patch, and it becomes the patch you're on. The screen says
   SAVED and the patch's number.

So SAVE, SAVE stores the sound where it came from, and SAVE, PRESET, SAVE copies it to another patch, for example
P01 changed and kept as P32 with P01 left as it was. Any other button lets it go without saving (SAVE CANCELLED) and
does nothing else. SAVE also keeps the settings: the octave and the patch you're on (the FM-1 starts on it next
time). While something isn't saved, SAVE is lit and the patch shows * at the bottom of the screen (P01*).

![After OCT+ and PRESET: WAVE SQUARE, OCT +1, P01 with *, SAVE waiting](img/screen-settings.png "Changed, not saved yet")

Kept without SAVE, two seconds after a change once the FM-1 is quiet: the four sequences and the patch's (see SEQ), and every GLO
setting (see Global settings). Not saved: AFX
mode (off at each start) and whether the sequencer is playing.

### Backup and restore

A backup is one file on your computer holding everything the FM-1 has saved: the patches, the sequences, Drum Something 400's
patterns and songs, the RND seeds and the settings. It leaves out the panel's calibration and the Bluetooth pairings, which belong
to that FM-1. Make one over USB from the site's Backup page (Chrome or Edge), or from a terminal in fm1-base:

```
python3 tools/fm1_backup.py backup my.bs2 --magic BS2B
python3 tools/fm1_backup.py restore my.bs2
```

**Press SAVE first:** a sound or drums changed but not saved aren't in the backup. The FM-1 can play on while it backs up.

**A restore replaces all of it.** Stop the drums, the sequencer and the arp first, and let go of the keys (otherwise the FM-1 says STOP FIRST, and on its screen what plays; an echo or room still ringing is fine, and so is the organ's ROTOR NOISE). It takes in the whole file and checks
it before changing anything, then asks on its screen: RESTORE FROM USB? SEL for yes, HOME for no. A cut cable, a damaged file or
HOME changes nothing. Afterwards it comes up on HOME, as at power-on.

This is apart from SysEx (below), which moves Bass Station II patches to and from editors.

---

## 12. SysEx: a Bass Station II editor

Bass Something 2 reads and writes Novation Bass Station II patch dumps, so a Bass Station II editor or librarian can store
its sounds, and Bass Station II patches (`.syx` files) can play on the FM-1. SysEx goes over the USB cable only.

The website's [SysEx page](https://imijes.github.io/bass-something-2/sysex/) does all of this from Chrome or Edge, with
no other software: it gets the sound or all 128 patches and saves them as a `.syx` file, and sends `.syx` files to the
FM-1 with the pause between messages set for you.

**From the FM-1 to an editor:**

- On GLOBAL DUMP (the last GLO page), press SEL: the sound goes out as one dump, with its name (a patch with no name goes
  as Bass Smth 2 and its number, Bass Smth 2 01).
  The screen says SYSEX SENT.
- On GLOBAL DUMP (the last GLO page), press FX: all 128 patches go out as a bank, each with its name and addressed to its
  own patch number (0 to 127), as a Bass Station II bank file is. Record them into one `.syx` file
  and it's a backup: sent back, each patch returns to its own slot. The patch you're on goes as it sounds now, with
  changes not yet saved.
- A computer can ask for the sound: SysEx `F0 7D 42 53 32 01 F7` sends the same dump as SEL on GLOBAL DUMP.
  `F0 7D 42 53 32 03 F7` sends the whole bank, as FX on GLOBAL DUMP. `F0 7D 42 53 32 02 F7` sends the RND
  SEED slot's patch to the RND Synth instead (see RND Synth).

**From an editor to the FM-1:** choose the FM-1 as the editor's MIDI output and send the patch (in an editor, it's
usually called Send or Send to synth). Any Bass Station II patch dump works, with a name (firmware 2.5 and later) or
without one. A dump sent as the current sound loads into the sound you're playing now, and the screen says SYSEX
LOADED and the patch's name, which it takes as its own. Press SAVE twice to keep it in the patch you're on, or SAVE, PRESET to another patch, SAVE to keep it
there.

**A whole bank:** a Bass Station II bank file (a `.syx` of up to 128 patches, each addressed to its patch number, as
sound packs and librarians save them) loads straight into the FM-1's patches, names and all: patch 0 into P01, 1 into
P02 and on to 127 into 128, so a whole Bass Station II's bank comes over as it is. The screen says BANK IN and the
first one's name, and a second after the last one it saves the bank and says BANK LOADED and how many came in (128
PATCHES for a whole Bass Station II bank). **This replaces the patches it reaches, without SAVE**: send GLOBAL
DUMP's bank to the computer first if you want to keep them. Each patch keeps its own sequence, tempo and gate.

From v0.3 the file can go as fast as the computer sends it: the FM-1 queues the messages and holds the computer back
while it catches up, so none is lost. Firmware before v0.3 took one SysEx message at a time and dropped one that came
while it was still busy with the last: with it, send with a pause between messages (20 ms is enough in testing; 50 ms
leaves room; most librarians, SysEx Librarian on macOS among them, have a setting for it). If BANK LOADED counts fewer
than were sent, send it again with a longer pause.

A dump carries what the two synths share, including both oscillators' tuning, the mod envelope's pulse width depths,
the two velocities, the envelopes' triggering and retriggering, and the filter's key tracking (firmware 2.5's; a dump
from before it tracks fully, as those Bass Station IIs did). It carries the LFOs' speed (all 8 bits), delay, slew, keysync and
sync too, and Osc Filter Mod. It doesn't carry what the FM-1 lacks (paraphonic mode, the oscillator error), or what nobody has yet found the place of in a dump: the envelopes'
retrigger count and fixed sustain (later firmware's), the VCA limiter and the external input's level. Those come in as a Bass Station
II's initial patch has them. The arp's mode (PLAY and REC too), octaves, rhythm and swing come and go with it. The FM-1's own extras (the sequence, the tempo, the gate) stay as
they were when one comes in. Settings the FM-1 doesn't have go out as a Bass Station II's initial patch has them.
Values beyond what an FM-1 control can reach are brought to its nearest.

---

## 13. RND Synth

![The RND Synth Companion splash: the RND Synth and the FM-1 side by side on black between RND SYNTH and COMPANION in cyan](img/screen-rnd-splash.png "GLO held: the RND Synth Companion's splash")

For owners of Cyma Forma's RND Synth (firmware 1.4 or later), Bass Something 2 is its companion and its remote. It
keeps 32 of the RND Synth's patches and sends one back when you want it again, it sets what the RND Synth holds across
new patches (its type, key and tracks), and it mixes the RND Synth's four tracks. None of this changes Bass Something
2's own sound; a new patch's tempo does become the FM-1's (see Tempo below).

**Connecting:** plug the RND Synth and the FM-1 into a computer by USB, and pass MIDI between them both ways (a DAW, or
a MIDI router that passes SysEx). From the RND Synth to the FM-1: its SysEx and its notes. From the FM-1 to the RND
Synth: its SysEx, and its channel messages (a root is set with a note on channel 1, a scale with CC 9 on channel 1,
the tracks' levels and reverb with CCs on channels 2 to 5). If the FM-1's keys also go to the RND Synth, set GLOBAL
MIDI's CHANNEL to something other than 1, or every key you play sets the RND Synth's root.

**Clock:** the RND Synth never sends MIDI clock. It follows the FM-1's (GLOBAL CLOCK's SEND CLK on), or a master
clock that drives both.

Hold GLO for a second for the RND pages, then press GLO for the next one: RND SEED, RND PATCH, RND TRACKS, then
RND SEED again. Hold GLO for a second again to go back to GLOBAL. They use the whole screen under the tabs, in larger print, so
the keys' strip and the status line (octave, patch, volume) are hidden while they're open. They're kept off GLO's own pages, as only RND Synth owners need them.
Opening them asks the RND Synth how it is (its firmware, its patch, its locks, its tracks), and each page shows it.
As they open, a splash fills the screen for a moment: RND SYNTH, the RND Synth beside the FM-1, then COMPANION, in cyan. Any
button or knob skips it.

At the right of each page's own bar is the seed the RND Synth is playing (PLAYING F34E8559; NOT HEARD YET until it
has answered).

### RND SEED: the patches you keep

![RND SEED: slot S01 with seed F34E8559 and its words, the Locks and Playing LEDs, what the RND Synth plays, then the slot knob and the Save, Send and Ask buttons](img/screen-rnd-seed.png "GLO held: RND SEED")

An RND Synth patch is its **seed** (a number, shown as eight digits, F34E8559, that it makes its music from) and its
**locks** (what it held when it rolled the patch). On RND firmware 1.4 the locks are part of the patch: the same seed
with other locks is another patch. Bass Something 2 keeps both, in 32 slots, S01 to S32, through power-off. They're a
table of their own, separate from the 32 patches, so saving a patch or loading a Bass Station II dump doesn't touch
them.

The display shows the slot's seed (dashes: the slot is empty). Beside it, **Locks** lights when the slot's patch holds
locks, and **Playing** when it's the patch the RND Synth is playing now. Under it are the patch's names, the words RND
pixels (Cyma Forma's web app) gives it: three for the seed, then up to three for its locks (VIABLE INJURY CLINIC CODE
INCH ABSURD). Type them into RND pixels to load the same patch there. Under the words: when it's the patch playing,
what the RND Synth says it is (SEQUENCE D OCTATONIC 99 BPM, then each track's engine, in cyan); otherwise what the slot
locks (ANY TYPE ANY ROOT ANY SCALE, then the engines held, - for none).

| Control | What it does |
| --- | --- |
| PRESET · SEED | Picks a slot, S01 to S32. The screen says the slot and its seed (LOCKED: with locks), or EMPTY. |
| SAVE | Keeps the patch the RND Synth is playing, seed and locks, in the slot. The screen says SEED SAVED, the slot and the seed. On this page SAVE doesn't store the FM-1's patch. |
| FX | Sends the slot's patch to the RND Synth: every lock let go, the slot's locks set, then its seed, a step every few milliseconds. The RND Synth plays exactly the patch you kept. The screen says RND SEED SENT. |
| SEL | Asks the RND Synth how it is again, for when it was changed elsewhere (in RND pixels, say). |

**Capturing:** each time the RND Synth makes a new patch, the FM-1 says RND SEED IN, the seed and its tempo
(RND SEED IN 1A2B3C4D 132 BPM), and shows it at the top right. Turn PRESET to a slot and press SAVE to keep it.

**Tempo:** a new patch comes with the RND Synth's tempo for it, and the FM-1 takes it as its TEMPO (40 to 240 BPM).
The arp, the sequencer and SEND CLK's clock follow at once, so when the RND Synth changes direction, the FM-1 moves
with it. If the RND Synth changes its tempo without a new patch, the FM-1 follows that too (RND TEMPO 147 BPM).
Between them TEMPO is yours to turn. Like any TEMPO change it's kept with the sequence after two seconds, once the
FM-1 is quiet (see SEQ).

### RND PATCH: the locks

![RND PATCH: the Type and Tracks switches with their LEDs, then the Root, Octave and Scale knobs and the All RND button](img/screen-rnd-patch.png "GLO held, then GLO: RND PATCH")

What the RND Synth holds across new patches. Each setting is RND (the RND Synth picks) or a
lock. Locks are kept by the RND Synth, through its button and through power-off. By each group's name, in cyan,
is what the RND Synth is playing now (SEQUENCE, 3 PLAYING, D OCTATONIC).

| Control | What it locks |
| --- | --- |
| SELECT · TYPE | RND, SEQ (sequence), DRN (drone) or JNG (jingles). The RND Synth plays the patch again in the new type at once. |
| ALGO · TRACKS | RND, or 1 to 4 tracks. At once, too. |
| K2 · ROOT | RND, or C to B: the key's tonic, from the next patch. |
| K3 · OCTAVE | The root's octave, −3 to +3. Only with a root locked. |
| K4 · SCALE | RND, or one of 20 scales (Major, Natural Minor, Harmonic Minor, Blues, the pentatonics, the modes, Whole Tone, Double Harmonic, Hungarian Minor, Phrygian Dominant, Hirajoshi, In Sen, Prometheus, Octatonic, Persian), from the next patch. |
| SEL · ALL RND | Lets every lock go, the engines' too. |

Locks change the patch's id: a patch kept after you lock something keeps those locks.

### RND TRACKS: the mixer

![RND TRACKS: Row Select at the left, then the four tracks, each with the engine it plays, the engine held, a level fader and a reverb knob](img/screen-rnd-tracks.png "GLO held, then GLO twice: RND TRACKS")

The RND Synth's four tracks, a strip each (K1 to K4), as Env Select picks the ENVELOPES' faders: **Row Select**
(PRESET) picks what K1 to K4 set, and the other rows dim. Each strip shows the track's number and the engine it plays
(in cyan; dim when the track isn't playing).

| Row | K1 to K4 set |
| --- | --- |
| Engine | The engine held on that track: RND, or SUBTR (subtractive), FM, ACID (303), NOISE, SPEECH, PLUCK (plucked string), SSAW (supersaw), HARM (harmonic). On a playing track it changes at once, and the patch is then "off-seed": no seed brings it back exactly. |
| Level | The track's level: the middle is the patch's own (0.0 DB), the top +6 dB, the bottom off. Said in dB. |
| Reverb | The track's reverb send: the middle is the patch's own, the bottom dry, the top as wet as the RND Synth goes. Said in dB. |

Levels and sends go back to the middle with every new patch, as on the RND Synth.

### Playing its tracks

The RND Synth plays its tracks on MIDI channels 1 to 4. Set GLOBAL MIDI CHANNELS' BASS (K1) to one of them, and the FM-1
plays that track's notes with its own sound. On ALL, the four tracks share the FM-1's one voice, each new note cutting
off the last.

### Its messages

The RND Synth's SysEx is `F0 6F 62 78` then a message number: `10` and five 7-bit parts, lowest first, is the seed.
A computer can send it the same way, or have the FM-1 send the RND SEED slot's patch with `F0 7D 42 53 32 02 F7`.

---

## 14. MIDI and audio

MIDI comes in over USB, Bluetooth and the TRS jack. A note on GLO's channel plays the voice (or the arp, or
transposes the sequencer). MIDI clock and start drive the arp and the sequencer (see SYNC). Control changes on GLO's
CC CHAN turn the sound's knobs (see Control changes below). Pitch bend, the mod wheel (CC 1) and aftertouch (channel or
poly) on GLO's channel play the bass as its own wheels and keys' pressure do, as FX's WHEELS and AFTERTOUCH set them
(section 4's mods). They are settings, not a patch's, so every sound shares them. The piano and the drums ignore them.
Program Change on the bass's channel (GLOBAL MIDI CHANNELS' BASS; ALL takes any channel, OFF ignores it) selects a
patch directly: program 0 is P01, 1 is P02, up to 127 for P128. It works from any page, keeps the arp or sequencer
running as PRESET does, and shows PATCH and the number on the screen. Program Change on other channels is ignored.
Other messages are shown on the bottom line but change nothing.

The keys go out over USB and Bluetooth: their notes with velocity, and their pressure as poly aftertouch.

### Global settings (GLO)

GLO opens the global settings; press it again for the next page. They belong to the FM-1, not to a patch, and they
save themselves: two seconds after you change one, once the FM-1 is quiet (see SEQ), it's kept through power-off,
without SAVE (so a GLO change never
writes over your patch), and SAVE doesn't light for them. Each page is a GLOBAL panel with its own bar, one subject to a page: MIDI Channels, CC Channels, Connect, Clock, Keys, Audio, Display, Motion and
BS2 SysEx Dump (GLOBAL MOTION's are the motion recorder's, live only as its loop is: see Motion recorder). GLOBAL MIDI CHANNELS sets the channel each instrument plays and sends its notes on, K1 to K4: Bass (1 by default), Drums
(10), Piano (3) and Organ (4); GLOBAL CC CHANNELS the channel each one's knobs answer MIDI CC on, on the same knobs
(1, 10, 3 and 4). Each knob's channel is printed beneath it. A red display shows the main value where a page has one: GLOBAL CLOCK's the tempo (while MIDI clock leads, its tempo as measured over
every two beats; dashes until then) with the clock's state beside it, GLOBAL DUMP's the patch. GLOBAL DISPLAY shows the
firmware's version (VERSION v0.9.6). The on/off settings are slide switches.

On every GLO page, the right of the page's own bar shows the audio's load (for a moment after a change, what changed
instead), for example **CPU0 34/41**. The first number is the
load now, as a percentage of the time the FM-1 has to make each block of sound. The second is the highest it reached
in the last five seconds. **CPU1** under it is the FM-1's second core, which shares the sound's work with the first (the
piano's voices split between them, the organ, the Space Echo and the reverb) (**CPU1 OFF**: one core is doing it all). If the sound ever misses its deadline (a dropout, heard as
a click), a count follows in cyan, for example **CPU0 97/100 !2**, and stays until the FM-1 is switched off. A click without the count going up came
from something else. A count after CPU1, for example **CPU1 52/56 ~37**, is how many voices the overload's guard has
faded to keep up (see Organ Something B3). A write to memory (SAVE, a patch change, and the sequence and GLO settings keeping themselves) holds
up the sound for a moment. In silence nothing is heard and it isn't counted; while something is sounding, it counts.

![GLO MIDI CHANNELS: the Bass, Drums, Piano and Organ note channel knobs](img/screen-glo-channels.png "GLO: MIDI CHANNELS")
![GLO CC CHANNELS: the Bass, Drums, Piano and Organ CC channel knobs](img/screen-glo-cc.png "GLO, again: CC CHANNELS")
![GLO CONNECT: how Bluetooth and USB stand (a keyboard connected), then the USB Host, Bluetooth and AT Out switches](img/screen-glo-connect.png "GLO, again: CONNECT")
![GLO CLOCK: the tempo 120 on the display and what the clock is doing, then the Tempo knob, the Send Clk switch and the Sync knob](img/screen-glo-clock.png "GLO, again: CLOCK")
![GLO KEYS: what each does, then the Velocity and Knobs knobs, the Local switch and the Route knob](img/screen-glo-keys.png "GLO, again: KEYS")
![GLO AUDIO: what each control does, then the CPU Boost switch, the Speaker switch and the Tune knob](img/screen-glo-audio.png "GLO, again: AUDIO")
![GLO DISPLAY: what the pop-ups are, then the Knob Zoom switch, the Hints switch and the Pop-ups knob](img/screen-glo-disp.png "GLO, again: DISPLAY")
![GLO DUMP: P01 on the display, then the All 128 button (FX) and the Sound button (SEL)](img/screen-glo-dump.png "GLO, again: DUMP (the last)")

Holding GLO for a second opens the RND pages, for the RND Synth: see RND Synth.

| Page | Control | Setting |
| --- | --- | --- |
| MIDI | PRESET CC CHAN (CC CHANNEL) | OFF, 1 to 16 (1 is the default), or ALL. Control changes on that channel turn the sound's knobs (see Control changes). It is separate from CHANNEL, so a controller can use its own channel without playing notes. |
| MIDI | K1 CHANNEL | OFF, 1 to 16 (1 is the default), or ALL. In: notes on that channel play (ALL: any channel; OFF: none). Out: the keys' notes on it (ALL: channel 1; OFF: none). |
| MIDI | K2 LOCAL (LOCAL CONTROL) | ON (the default): the keys play the voice. OFF: they only send MIDI, for a computer that plays it back. The sequencer, the arp from MIDI notes, and MIDI in still play. |
| MIDI | K3 AT OUT (AFTER TOUCH OUT) | The keys' pressure out as poly aftertouch: ON (the default) or OFF. |
| MIDI | K4 BLUETOOTH (BLUETOOTH MIDI) | Bluetooth on (the default) or off, at once. |
| MIDI | REC | Finds and connects a Bluetooth MIDI device (below). |
| CLOCK | K1 TEMPO | The tempo, the same setting as ARP's K1, kept with the patch. While MIDI clock is followed, the knob shows the clock's tempo and turning it changes nothing. |
| CLOCK | K3 SEND CLK (SEND MIDI CLOCK) | ON (the default): MIDI clock goes out at the tempo, and PLAY sends start and stop. Not while following MIDI clock. |
| CLOCK | K4 SYNC (CLOCK SYNC) | What the arp and the sequencer follow. AUTO (the default): MIDI clock while it comes in, else the tempo. INT: the tempo only. EXT: MIDI clock only (without it they wait). While following, a MIDI start begins again from the first step. |
| AUDIO | K2 CPU BOOST | OFF (the default) or ON: the processor at 396 MHz instead of 360, for more room on busy songs. It takes effect at the next start: until then the switch reads RESTART. |
| AUDIO | K3 SPEAKER | The FM-1's speaker, which only ever plays with nothing in the headphone jack. FLAT (the default): as it is. BASS+: the bass the small speaker cannot play, heard through its harmonics. OFF: the speaker silent. Headphones and USB audio stay as they are whatever this is set to: stereo, and with none of BASS+. |
| AUDIO | K4 TUNE | The master tune, −50 to +50 cents (0 is the default). |
| KEYS | K1 VELOCITY | The keys' velocity curve: SOFT (louder for a light touch), NORMAL (the default), HARD, or OFF (every key at velocity 100). |
| CONTROLS | K4 KNOBS (KNOB RESPONSE) | How far the knobs go as you turn them faster. FINE: always one step a click. NORMAL (the default): up to 8 steps a click on a quick spin. FAST: up to 12, and sooner. COARSE: two steps a click even turned slowly, up to 16. Only the knobs with a wide range (levels, Frequency, Tune, Tempo, the LFOs' speeds and so on); switches and short lists always move one position a click. Drum Something 400's pattern and song numbers and its tempo move one a click when turned slowly, at any of these. |
| DISPLAY | PRESET KNOB ZOOM | AUTO (the default): as you turn an encoder, the panel zooms in on its control (twice the size) and back out a second after you stop; on HOME, a MIDI CC dives in, one camera move: the small panel zooms in on the control's section until it fills the screen, becomes that section's own page and zooms on in to the control, stays while the CCs come, then pulls the same way back out to HOME (a turn of your own while that page is up keeps you there). OFF: no zoom. |
| DISPLAY | K3 HINTS | ON (the default): as you turn a knob, a few words on what it does show under its value; as you press a button, over the keys (a section's button: the page its next tap opens). OFF: none. See The screen. |
| DISPLAY | K4 POP-UPS (POP-UP TIME) | How long the pop-ups stay: the controls' labels as a page opens, a knob's value after you turn it, and the hints. OFF: no labels or button hints, and a value only while the knob turns. 1.5 S (the default), 2 S or 3 S. ALWAYS: until you turn another knob or open another page. |
| DUMP | SEL (Sound) | Sends the sound as one Bass Station II patch dump (SysEx). See SysEx. |
| DUMP | FX (All 32) | Sends all 32 patches as a Bass Station II bank (SysEx), which loads back into the same patches. See SysEx. |
| RND (GLO held) | | The RND Synth's patches, locks and tracks. See RND Synth. |

### Control changes

With CC CHAN set, a controller or a Bass Station II editor can turn the sound's knobs over MIDI. The FM-1 uses the
Bass Station II's own CC numbers. Control changes on any other channel, and numbers not in the table, are ignored. A
change marks the patch as edited (SAVE lights up), and it shows on the screen but isn't spoken.

Each value is spread across the knob's range. A knob that goes both ways (such as FINE or an envelope depth) is at
zero at 64. A switch is on at any value above 0. The ranges (16' to 2') take 63 to 66, like a Bass Station II. Other
choices take their number from 0: for example, SUBWAVE takes 0 for SINE, 1 for PULSE and 2 for SQUARE. Where the Bass
Station II uses two CCs for one knob (cutoff 16 and 48, for example), the FM-1 reads the first.

| CC | Page | Knob |
| --- | --- | --- |
| 5 | PORTA | GLIDE TIME |
| 7 | MASTER | the bass's Volume (a setting: SAVE stays dark) |
| 16 | FILTERS | FREQUENCY |
| 17 | FILTERS (its mods) | LFO 2 depth |
| 18 | LFOS | LFO 1 speed |
| 19 | LFOS | LFO 2 speed |
| 20 | SUB OSC + MIXER | OSC1 level |
| 21 | SUB OSC + MIXER | OSC2 level |
| 22 | SUB OSC + MIXER | SUB level |
| 23 | SUB OSC + MIXER | NOISE level |
| 24 | SUB OSC + MIXER | RING level |
| 25 | SUB OSC + MIXER | EXT level |
| 26 | OSCILLATORS (Osc 1) | FINE |
| 27 | OSCILLATORS (Osc 1) | COARSE |
| 28 | OSCILLATORS (Osc 1) | LFO 1 depth |
| 29 | OSCILLATORS (Osc 2) | FINE |
| 30 | OSCILLATORS (Osc 2) | COARSE |
| 31 | OSCILLATORS (Osc 2) | LFO 1 depth |
| 70 | OSCILLATORS (Osc 1) | RANGE |
| 71 | OSCILLATORS (Osc 1) | MOD ENV depth |
| 72 | PULSE WIDTH (Osc 1) | Mod Env |
| 73 | PULSE WIDTH (Osc 1) | LFO 2 |
| 74 | PULSE WIDTH (Osc 1) | Manual |
| 75 | OSCILLATORS (Osc 2) | RANGE |
| 76 | OSCILLATORS (Osc 2) | MOD ENV depth |
| 77 | PULSE WIDTH (Osc 2) | Mod Env |
| 78 | PULSE WIDTH (Osc 2) | LFO 2 |
| 79 | PULSE WIDTH (Osc 2) | Manual |
| 80 | SUB OSC + MIXER | SUBWAVE |
| 81 | SUB OSC + MIXER | OCTAVE |
| 82 | FILTERS | RESONANCE |
| 83 | FILTERS | Type: 0 CLASSIC, 1 ACID |
| 84 | FILTERS | Shape: 0 LP, 1 BP, 2 HP (CLASSIC only) |
| 85 | FILTERS | MOD ENV depth |
| 86 | LFOS | LFO 1 delay |
| 87 | LFOS | LFO 2 delay |
| 88 | LFOS | LFO 1 wave |
| 89 | LFOS | LFO 2 wave |
| 90 to 93 | ENVELOPES (Amp Env) | ATTACK, DECAY, SUSTAIN, RELEASE |
| 94 | EFFECTS | DISTORTION |
| 95 | EFFECTS (its mods) | LIMITER |
| 102 to 105 | ENVELOPES (Mod Env) | ATTACK, DECAY, SUSTAIN, RELEASE |
| 106 | FILTERS | Slope: 0 12, 1 24 (CLASSIC only) |
| 108 | ARP | on or off |
| 109 | ARP | LATCH |
| 110 | OSCILLATORS (the pulse width's view) | SYNC 1-2 |
| 111 | ARP | OCTAVES, K4 (SEQ in PLAY and REC) |
| 112 | ENV MOD (Amp Env) | VELOCITY |
| 113 | ENV MOD (Mod Env) | VELOCITY |
| 114 | FILTERS | OVERDRIVE |
| 115 | EFFECTS | OSC FILTER MOD |
| 116 | ARP MODS | SWING |
| 118 | ARP | MODE, K3 (6 PLAY, 7 REC, as the Bass Station II sends them) |
| 119 | ARP | RHYTHM, K2 |

**Space Something 201:** its knobs and the three instruments' sends into it, on the same channel and on the piano's
CC channel (PIANO CC, GLOBAL CC CHANNELS). On the piano's channel the bass's own CCs are left alone, so a controller
there works the echo without touching the patch. They set its settings, not the patch, so SAVE doesn't light. MODE
takes 0 to 11 (11 is REVERB ONLY). BASS, TREBLE and TEMPO SYNC have no CC.

| CC | Knob | CC | Knob |
| --- | --- | --- | --- |
| 3 | MODE | 47 | INPUT |
| 9 | REPEAT RATE | 117 | WOW |
| 14 | INTENSITY | 12 | BASS SEND |
| 15 | ECHO VOLUME | 13 | DRUM SEND |
| 8 | REVERB VOLUME | 107 | PIANO SEND |

**One channel for everything:** no CC number does two things, so the bass, the drums and the piano (and the echo) can
all share one channel, or ALL, and a controller still reaches each on its own. The bass keeps the Bass Station II's
numbers; the others use numbers it leaves free, and MIDI's standard ones where there is one (the sustain pedal, 64).
The drums' tunings (48 to 60) sit on the numbers where a real Bass Station II sends the fine half of a knob, so a Bass
Station II played into the FM-1 on a shared channel can nudge them.

| Instrument | CCs |
| --- | --- |
| Bass | 1, 5, 7, 16 to 31, 70 to 95, 102 to 106, 108 to 116, 118, 119 (the Bass Station II's) |
| Drums | 33 to 37 and 39 to 46 volume, 48 to 60 tuning, 66 roll, 67 roll rate |
| Piano | 11, 61 to 65, 68, 69 |
| Space Echo | 3, 8, 9, 12 to 15, 47, 107, 117 |
| PROX | 4, its target (on the bass's and the piano's CC channels) |

**The RND Synth:** its notes come in on channels 1 to 4. Keep CC CHAN on another channel, or OFF, and its messages
can't change the sound.

### Bluetooth

Bass Something 2 advertises over Bluetooth as "FM-1" and four characters of its own, such as "FM-1 1F2D", so two FM-1s can
be told apart. On a Mac, open Audio MIDI Setup, choose Window > Show MIDI Studio, click the Bluetooth button, then
Connect next to the FM-1. On an iPad or iPhone, connect from a music app's Bluetooth MIDI settings. BLE at the bottom
of the screen lights while connected, and the GLO button pulses slowly while anything is connected over Bluetooth (a
computer, a phone or a device).

Bluetooth MIDI has one link at a time: a computer or phone connected to the FM-1, or a device the FM-1 connected to
(below), not both. While one is connected, the other can't connect: disconnect it first.

To switch Bluetooth off, press GLO twice for GLOBAL CONNECT and turn K3 (BLUETOOTH) to OFF: the FM-1 stops advertising and
drops any connection. Turn it back to ON to switch it on again. It is kept for the next start.

To connect to a Bluetooth MIDI device, such as a keyboard or a controller, put the device in its pairing or
advertising mode, then press GLO twice for GLOBAL CONNECT and press REC: the screen says BLE SCANNING. Turn ALGO to
pick the device by its name, and press REC again to connect. DEV at the bottom lights while it's connected, GLOBAL
CONNECT's Bluetooth line says Connected and its name, and the bottom line shows the last message it sent. Press REC once more (on GLOBAL CONNECT) to disconnect.

### PROX: distance as a knob

PROX turns one knob by how far a Bluetooth MIDI controller or phone is from the FM-1: touching it is the knob's
lowest, arm's length its highest, a sweep between them the knob turning. It reads the strength of the Bluetooth link's
signal, so anything connected works: a device the FM-1 joined (REC, above) first, else a computer or phone. It follows
the controller or phone, not a hand: something passing between them barely moves it, and a shake only blurs it.

On GLOBAL CONNECT (GLO twice), turn PRESET (PROX) to pick the knob, or OFF. It can turn the knobs the motion
recorder records but the drums' volumes, in this order: the bass's FREQUENCY, RESONANCE, ARP RHYTHM and ARP OCTAVES,
each drum's tuning, then the Space Echo's MODE, its three sends, WOW, REVERB VOLUME, ECHO VOLUME, INPUT, INTENSITY
and REPEAT RATE. The Prox line shows the knob
and where PROX has it, 0 to 127, with the signal under it. While it's on, PROX holds that knob: a turn by hand lasts until the controller moves. Picking a knob doesn't change it: PROX waits until PRESET has rested on it for a moment and the controller then moves, so scrolling the list leaves every knob it passes as it was.
PROX's moves are recorded by the motion recorder like a hand's. A controller can pick the target too: CC 4 (MIDI's Foot Controller) on the bass's or the piano's CC channel, in the
list's order, each target a span of its values so a short fader can land on one, the most played wider:

| CC 4 | Target |
| --- | --- |
| 0 to 2 | OFF |
| 3 to 10 | FREQUENCY |
| 11 to 17 | RESONANCE |
| 18 to 20, 21 to 23 | ARP RHYTHM, ARP OCTAVES |
| 24 to 88 | the drums' tunings, 5 each: Bass, Snare, Rim, Tom 1, Tom 2, Crash, Ride, Closed Hat, Open Hat, Claps, Tambourine, Cowbell, Cabasa |
| 89 to 109 | 3 each: MODE, BASS SEND, DRUM SEND, PIANO SEND, WOW, REVERB VOLUME, ECHO VOLUME |
| 110 to 115 | INPUT |
| 116 to 121 | INTENSITY |
| 122 to 127 | REPEAT RATE |

The target and the calibration are kept with the settings, not the patch.

To calibrate it to your controller and your reach, press SEL on GLOBAL CONNECT (PROX SWEEP NEAR TO FAR), sweep the
controller a few times between touching the FM-1 and arm's length, at the speed you'll play it, then press SEL again:
the screen shows the near and far it kept. Sweep rather than hold still: held out at arm's length, a body in the way
reads farther than a sweep ever reaches. Uncalibrated it uses -23 dBm touching and -50 at arm's length, a guess
that reaches only part of the range: calibrate it with what you'll use (an SP-1 reads about -8 sitting on the FM-1
and -61 at arm's length). The dB on the Signal line are close to real dBm, not exact.

The signal falls fastest in the first few inches, so PROX squares its reading to give the rest of the reach more of
the knob: with an SP-1, 6 inches out reads about a third up instead of over half. It updates 50 times a second, smoothed over about a tenth of a second close in and a quarter at arm's length (where
the signal moves least and wobbles most), and ignores a change of a single step, so a still hand doesn't make the
knob shimmer. The line under Prox shows the signal now and the near and far it's calibrated to (while calibrating,
the range swept so far). Past about a foot the signal changes only a few dB, so the last stretch to arm's length has
less to work with than the first few inches: if the knob tops out early, calibrate again with full sweeps.

### A USB MIDI keyboard (USB host)

The FM-1's USB port can play host to a USB MIDI keyboard, controller or synth instead of a computer. Press GLO twice for
GLOBAL CONNECT and turn K2 (USB HOST) to ON: the screen says USB HOST LOOKING. Plug the device in, through a powered USB
hub or a powered OTG adapter, and the screen names it (USB DEVICE and its name);
GLOBAL CONNECT shows it beside USB. Its notes, wheels and CCs come in as a computer's would, on the channels of GLOBAL
MIDI CHANNELS, and the FM-1's keys and sequences go out to it. Unplugged, any note it was holding stops (USB DEVICE LOST).

USB host mode gives no USB power: the FM-1 doesn't power the port, so a device that runs from USB power stays dark
plugged straight in. Power it from a powered USB hub, a powered OTG adapter, or its own supply.

While USB HOST is on there is no computer: no USB audio, no MIDI to a computer, no backup and no updates. Turn it OFF
to give the port back to the computer. It is always OFF at power-on, so the computer finds the FM-1 after any restart.

### USB audio

Over the USB cable the FM-1 is also a sound card. A computer can record what it plays (an input named "Bass Something 2 FM-1"),
and can play through it: choose "Bass Something 2 FM-1" as the output, and its sound comes out of the FM-1's speaker and
headphones, mixed with the FM-1's own, at MASTER's volume.

Its input has eight channels: the mix on 1 and 2, at full level whatever MASTER is set to (MASTER sets only the
headphones and the speaker), then each instrument alone, as it comes into MIX HOME before its channel's knobs: the
bass on 3, the drums on 4, the piano on 5, the Space Echo's return on 6 and the organ's left and right on 7 and 8.
Most apps record 1 and 2; a DAW can take every channel as its own track. While a screen mirror watches (below), 3 to
8 are silent.

The speaker has one driver, so it plays left and right summed to mono, and a sound panned to either side is not lost. Headphones stay in stereo. The FM-1 knows when something is in the headphone jack, so SPEAKER (GLO AUDIO) only ever changes the speaker.

That output is also the FM-1's Ext input, as the Bass Station II's Ext In socket is: turn the mixer's Ext up (SUB OSC + MIXER,
K3 to Ext, then K4) and the computer's sound goes through the synth instead, into the mixer with the oscillators, then
the filter, the amp envelope and the distortion. Like the Bass Station II's, you hear it only while a note plays (the
amp envelope opens it), so hold a key, use LATCH, or let the arp or the sequencer play the envelope. Its two sides are
mixed into one, as the synth is mono. With Ext at 0 the computer's sound plays straight through, as above.

### Screen mirroring

The FM-1's screen and panel can show live on an iPhone or a computer, over the USB cable. There's nothing to turn on:
connect the FM-1 and open a mirror app, and it starts; close the app or unplug, and it stops.

- **FM-1 Live** on an iPhone: connect the FM-1 to the phone by USB cable and open the app.
- **FM-1 Big Screen** on a computer ([pfkellogg/fm1-mirror](https://github.com/pfkellogg/fm1-mirror)): connect the FM-1 by USB and open it.

It's USB only, not Bluetooth, and USB HOST (GLOBAL CONNECT) must be OFF. While a viewer watches, and for ten seconds
after it stops:

- The USB audio's instrument channels (3 to 8) are silent; the mix on 1 and 2 plays on.
- The HOMEs' animations (the scope, the piano's bars, the meters) run at a third of their rate, and at two frames a
  second while the song is busy.
- The overload's guard steps in a little sooner.

All three leave the FM-1 more time for its sound, as the mirror's USB traffic takes some. A very busy song can still
drop out now and then, with FM-1 Live most of all: close the viewer while you record, turn on CPU BOOST (GLOBAL
AUDIO), or mirror lighter songs.

---

## 15. The screen reader

Bass Something 2 tells a screen reader what's on its screen, through the
[FM-1 Screen Reader](https://charlesvestal.github.io/fm1-reader/): the page, the patch and the settings when the
reader starts listening, then each change as it happens (a knob's whole name and value, SAVED, SYSEX LOADED). The
emulator does the same, with your own screen reader or with its built-in voice.

---

## 16. Troubleshooting

**No sound:** turn MASTER up. Check the mixer's levels on SUB OSC + MIXER (EDIT three times) and the Frequency on the FILTERS (FX); a random sound can be
quiet. On GLOBAL KEYS, LOCAL must be ON for the keys to play. On MIX HOME, check the channel isn't muted (its key
dark) or silenced by another's solo, and that its VOLUME isn't OFF.

**A key plays the wrong sound, a different one on each key:** AFX mode is on (AFX at the bottom, left of VOL). Hold ARP or
SEQ for a second to turn it off.

**A note keeps sounding (stuck):** another device sent its note-on but its note-off never arrived. The note's key is
lit: press it and let go, and the note stops. If OCT- or OCT+ is lit instead, the note is out of the keys' reach: press
the lit OCT button. Changing the octave lets every held note go.

**The arp or the sequencer doesn't move:** on GLOBAL CLOCK, SYNC is EXT and no MIDI clock is coming in. Set it to AUTO.

**My change is gone:** picking another patch on the MASTER page drops what wasn't saved. Press SAVE before you move.

**An editor doesn't receive or send dumps:** SysEx goes over USB only. Choose the FM-1 as the editor's MIDI input to
receive and as its MIDI output to send.

**The drums are too loud or too quiet against the synth:** turn the drums' VOLUME on MIX HOME (K2), the drums' MASTER (K2 on a drum page), or one drum's VOLUME (K3).

**Clicks while the screen is mirrored:** the mirror's USB traffic takes some of the FM-1's time. Turn on CPU BOOST
(GLOBAL AUDIO, from the next start), or mirror lighter songs (see Screen mirroring).

**A Bluetooth MIDI device won't connect, or a computer can't find the FM-1:** Bluetooth MIDI has one link at a time.
Disconnect the other one first: REC on GLOBAL CONNECT drops a device; disconnect the computer or phone from its own
Bluetooth settings.

**USB HOST stays at Looking and never finds the device:** the FM-1 gives no USB power in host mode, and a device
that sees no power never answers, even one running on its own batteries. Connect it through a powered USB hub (the FM-1
into the hub's upstream port with an OTG adapter or a C-to-A cable) or a powered OTG adapter, then unplug and replug the
device, or turn USB HOST off and on: the FM-1 tries a device once each time it's plugged in. A straight USB-C to USB-C
cable between two devices doesn't work. Not every device connects yet, even with power: a USB MIDI 1.0 device at full
speed is what host mode supports.

**A USB device's audio doesn't come through in USB host mode:** host mode takes a device's MIDI only, not its USB
audio, so Ext (SUB OSC + MIXER) stays silent. To put a device's sound through the synth, connect the FM-1 and the
device to a computer instead (USB HOST off) and send the device's audio to the "Bass Something 2 FM-1" output (see USB
audio).

**The installer doesn't find the FM-1:** use Chrome or Edge, allow MIDI when asked, and close other programs that use
the FM-1's MIDI port. If it still isn't found, the installer lists the computer's other MIDI ports to try: a Mac can
show the FM-1 under another name.

**The FM-1 doesn't start after an install:** after two failed starts it starts in SAFE MODE, with no sound. Press
PLAY to try the firmware again. If safe mode also fails twice, the FM-1 drops into the chip's own update mode: put the
stock firmware back, then install again. For details, see felucca-bsp's `tools/fm1_rescue.sh`.

**Update mode by hand:** hold REC while you switch the FM-1 on. With m-bootloader installed, that shows its menu.
Without it, REC starts the chip's own update mode, which only the rescue tool can reach.

---

## 17. Credits

Bass Something 2 is by **John Brown** ([@imijes](https://github.com/imijes)), under MPL-2.0. It's built on the work of others:

- **Charles Vestal** ([@charlesvestal](https://github.com/charlesvestal)): fm1-base, the template and platform this
  firmware is built on, and the platform layer of the FM-1 firmwares it comes from.
- **Leo Kuroshita** ([@kurogedelic](https://github.com/kurogedelic), [Hügelton Instruments](https://hugelton.com)):
  Felucca, the firmware fm1-base grew from, and felucca-bsp, which it runs on. Used under MPL-2.0 with his permission.
- **keremimo** ([@keremimo](https://github.com/keremimo)): MIDI clock and transport sync in felucca-bsp.
- **Henri David** (Optimist): the Bluetooth stack this firmware runs, its Bluetooth MIDI and
  pairing, written from the Bluetooth specifications. Used under MPL-2.0 (it
  is offered under GPL-3.0 or MPL-2.0).
- **Chris Farrell** ([@seajaysec](https://github.com/seajaysec)): from fm-static, the web installer's finding of an
  FM-1 under any port name, and its package and update checks. Used under MPL-2.0 with his permission.
- **BS2-Web** by François Georgy ([francoisgeorgy/BS2-Web](https://github.com/francoisgeorgy/BS2-Web)): where each
  setting sits in a Bass Station II patch dump, which the SysEx import and export follow.
- **Tronstoner**: the chart of the Bass Station II's arp rhythms (2013, CC BY-SA), the source for rhythms 31 and 32.
- **Quixotic7** ([@Quixotic7](https://github.com/Quixotic7)): RemoteFM1 for iOS and its `.rfm1` format, which runs
  this firmware on an iPhone or iPad.
- **Groove OS** by Peter Gombos: the idea of running FM-1 firmware in the browser (no code from it).
- **Felucca**'s BASS+ by Leo Kuroshita: the name, and the idea of a small speaker suggesting the bass through its
  harmonics, for SPEAKER's (no code from it).
- **RND pixels** by Cyma Forma ([pixels.cymaforma.com](https://pixels.cymaforma.com/)): how an RND Synth patch is
  named (its seed and lock code, and their words), and the RND Synth's SysEx, which the RND pages follow.
- **BIP39**'s English word list (MIT licence, [bitcoin/bips](https://github.com/bitcoin/bips/blob/master/bip-0039/english.txt)):
  the words RND SEED names patches with.
- **Waterfall B3** by Universal Audio: the reference organ Organ Something B3's tone, percussion, scanner and Leslie were
  measured and tuned against, from our own recordings of it (no code or samples from it).
- Fonts: **Barlow** by The Barlow Project Authors and **Terminus** by Dimitar Toshkov Zhekov (both SIL OFL 1.1).

The full list for the platform underneath is fm1-base's `CREDITS.md` and `LICENSING.md`.

Novation and Bass Station are trademarks of Focusrite Audio Engineering Ltd.; M-VAVE and FM-1, Cyma Forma and RND,
Sequential Circuits and Drumtraks, RMI and Electra-piano, Roland and Space Echo, Hammond and Leslie, and Universal Audio
and Waterfall are trademarks of their owners. Bass Something 2 is not affiliated with Novation, M-VAVE, Cyma Forma,
Sequential, Roland, Hammond or Universal Audio.
