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
  While a viewer watches, the USB audio's instrument channels rest and the animations slow, for the sound's sake.
- **Space Something 201:** ECHO SENDS (SEL after ECHO MODS) sets each send PRE or POST its instrument's volume; ECHO
  TAPE has the echo's PAN; the motion recorder records ECHO VOICE's seven knobs.
- **Less overload:** the piano's voices are shared between the FM-1's two cores, and the guard looks ahead. When it
  has to trim, it fades the piano's released notes (never a held one) and thins the organ's quietest tonewheels,
  silently; GLO's CPU1 readout counts the trims. **CPU BOOST** on GLOBAL AUDIO runs the FM-1 at 396 MHz (from the next
  start) for busy songs.
- **Bluetooth audio out removed:** its delay was too long to play along to. Bluetooth MIDI and PROX stay. It freed
  33 KB of flash and 21 KB of RAM for the mixer.
- **Backups with SEND CLK on:** the MIDI clock now pauses while a backup, a restore or an update runs. Backups used to
  fail with SEND CLK on.
- **The panels** of every HOME redrawn from measurements of their photos.
- **The latest fm1-base and felucca-bsp:** among their changes, flash writes in short slices, a boot guard, a TRS
  MIDI fix and USB host through a hub.

The firmware is 527,596 B, with about 54 KB of flash and 29 KB of RAM free.
