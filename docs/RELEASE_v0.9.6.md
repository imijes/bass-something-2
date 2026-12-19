# Bass Something 2 v0.9.6

A mixer for everything, the screen on a phone or a computer, and the firmware on the latest fm1-base and felucca-bsp.
The full guide is `docs/MANUAL.md`.

- **Mix Something 850, the sixth HOME** (HOME on Space Something 201's HOME), its front panel inspired by the Acoustic
  850 and its mix bus by the Bastl Bestie:
  - **A channel each** for the bass, the drums, the piano and the organ: VOLUME (unity at noon, up to +20 dB into the
    bus), TREBLE and BASS shelves (±15 dB), and a REVERB send.
  - **MIX MODS:** each channel's SPACE send (the Space Echo's), PAN, and kick DUCK (the bass, the piano and the organ
    dip under each kick, up to 30 dB, with its release); BEASTIE, the mix bus: FEEDBACK, TONE, DRIVE and the
    limiter's CEILING.
  - **MASTER SPACE** (PRESET) and **MASTER REVERB** (ALGO): the Space Echo's and the reverb's returns.
  - **Mutes and solos** on the keys: F3 to C4 mute the bass, the drums, the piano, the organ and the echo, an octave
    up solos them. With the KEYBOARD LOCK on MIX they work from any page.
  - **One reverb for all:** the drums' room is now the reverb every instrument sends into. DRUM ROOM moved to MIX
    REVERB (FX on MIX HOME: DECAY, TONE, INPUT TONE), its level now MASTER REVERB.
  - **A limiter** at the end of the mix. The USB audio's master is the mix at full level, a line out; the FM-1's
    MASTER knob sets only the headphones and the speaker.
  - The motion recorder records MIX HOME's knobs, mutes and solos.
- **Screen mirroring:** the screen and panel live on an iPhone (FM-1 Live) or a computer (FM-1 Big Screen), over USB.
  While a viewer watches, the USB audio's instrument channels rest and the animations slow, for the sound's sake (in
  a busy song, to two frames a second). Mirroring a very busy song can still drop out now and then: close the viewer
  while you record, or turn on CPU BOOST.
- **Space Something 201:** ECHO SENDS (SEL after ECHO MODS) sets each send PRE or POST its instrument's volume; ECHO
  TAPE has the echo's PAN; the motion recorder records ECHO VOICE's seven knobs.
- **Less overload, no dropouts in a busy song:** with the drums, the bass, the piano, the organ and the echo all
  playing, the first core's load fell from 81-83 % (with dropouts) to 75-77 %.
  - **The piano's voices go where there's room:** each block, every sounding voice is made on whichever core has less
    to do. They used to be halved between the cores, so a busy bass and piano together overloaded the first core.
  - **The reverb and the echo cost less, sound the same:** the reverb runs at half the rate (its walls roll off far
    under it) and the echo's tape heads read more simply. Both were compared by ear with no difference heard. The
    reverb's memory is halved too.
  - **The guard looks ahead.** When it has to trim, it fades the piano's released notes (never a held one), and thins
    the organ's quietest tonewheels only when the organ's core is the one behind (it used to thin them for nothing).
    GLO's CPU1 readout counts the trims actually made, and the CPU0 readout no longer shows a miss ("!1") at every
    start: the panel's first moment, silent, is left out.
  - **CPU BOOST** on GLOBAL AUDIO runs the FM-1 at 396 MHz (from the next start) for the busiest songs.
- **Bluetooth audio out removed:** its delay was too long to play along to. Bluetooth MIDI and PROX stay. It freed
  33 KB of flash and 21 KB of RAM for the mixer.
- **Backups with SEND CLK on:** the MIDI clock now pauses while a backup, a restore or an update runs. Backups used to
  fail with SEND CLK on.
- **The panels** of every HOME redrawn from measurements of their photos.
- **The startup screen** names the Hammond B-3 too, among the instruments' "Inspired by" lines.
- **The manual's pictures** and the site's animations retaken from this release, a new one of Mix Something 850, the
  HOME tour round all six, and the web emulator built from it.
- **The manual's chapters in HOME's order:** the bass, then Drum Something 400, Piano Something 368X, Organ Something
  B3, Space Something 201 and Mix Something 850, each a chapter of its own (sections 6 to 10); the rest moved down,
  the credits now section 17.
- **MIX's buttons on GLO's pages:** FX on a GLO page opened from MIX opened the bass's FX; it opens MIX REVERB.
- **The bass's Volume** (MASTER, SELECT) shows its value while it turns, as the other instruments' volumes do.
- **A smaller firmware:** the code and data that run from RAM are stored packed and unpacked at each start (UPKR),
  freeing 17 KB of flash.
- **The latest fm1-base and felucca-bsp:** among their changes, flash writes in short slices, a boot guard, a TRS
  MIDI fix, USB host through a hub and with devices that need a second reset (an OXI ONE), a steadier Bluetooth MIDI
  clock, a fix for flash writes while the second core runs, and the classic install on Linux and ChromeOS (it used to
  stop after a few sectors).

The firmware is 512,768 B, with about 69 KB of flash and 29 KB of RAM free.
