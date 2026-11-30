# Bass Something 2 v0.9.5

The bass joins the drum patterns, CLOCK OUT keeps better time, saves keep the sound going, and the firmware is built on
the latest fm1-base and felucca-bsp. The full guide is `docs/MANUAL.md`.

- **The bass's part of each drum pattern:** as the piano and the organ have. On the bass's HOME, REC records the bass
  into the pattern playing (held: erase), PLAY turns its part on or off (held: undo the last pass), SEQ held clears it.
  It records what the bass plays: your keys, and the arp's or the sequencer's notes as they play them, legato steps
  included, and plays them back as recorded. While the part records, or has notes in the pattern, the drums' TRANSPORT
  doesn't start the bass's sequence over it. On the bass's HOME, PLAY no longer plays the sequence (the other bass
  pages' PLAY still does), and SEQ held no longer switches AFX mode (ARP held still does).
- **CLOCK OUT on time:** the MIDI clock's ticks go to USB at their exact time from a 10 kHz tick, instead of with the
  next audio block and USB poll. Measured on an FM-1: 0.12 ms of jitter (the old path: about 0.4 ms, with spikes up to
  1.5 ms). Bluetooth's clock is as before.
- **Saves keep the sound:** a save's flash erases run in windows of about 1 ms with the audio playing between them,
  instead of silencing it for about 17 ms.
- **Backups:** a backup now holds the bass's parts too (backup version 2). Backups from v0.9.4 and earlier still
  restore, with the bass's parts empty. A restore question left unanswered now says so, rather than "answered no".
- **The latest fm1-base and felucca-bsp:** among their changes, the newer FM-1s' screen driven by default, an update
  or a SysEx stream that could leave the FM-1 silent fixed, USB that no longer stalls when the computer isn't reading,
  and restore improvements.

The firmware is 532,292 B, with about 48 KB of flash and 17 KB of RAM free.
