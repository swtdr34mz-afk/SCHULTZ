# SCHULTZ – changes

The newest first. To release a new version: raise the number in VERSION and put its notes here under
"## <the new number>", each point on one line (the notes go into the Discord post as they are). After the merge into main the release is made by itself (auto-release.yml), the
downloads are built into it, and the website and the Discord post follow.

## 0.1.0
- First version: a mono and paraphonic synth with three oscillators (triangle to saw to a narrowing square, SEMI, DETUNE, PW, SYNC), ring modulator, noise and a DRIVE stage that pushes the mixer hard into the filter.
- One ladder filter with LP 24, LP 12, BP and HP, self-oscillating; ENV, KEYTRACK, VELOCITY and LFO 1 on the cutoff.
- PARA mode: up to 8 keys at once, each with its own three oscillators, through the one filter and envelopes.
- Two ADSR envelopes (single or multi trigger), two LFOs (incl. S+H and S+G, host sync, delay), a three-slot mod matrix, glide (on or legato), an arpeggiator (UP, DOWN, ALT, RND, ORDER, 1-4 octaves, swing) and a SPACE reverb.
- MIDI CC 74 moves the cutoff around the knob; right-click on any control for the DAW's menu (MIDI Learn).
- 34 factory sounds: basses, leads, PARA chords and pads, arps, FX and drums.
- VST3 for Windows, VST3 / AU / Standalone for the Mac, VST3 / LV2 / Standalone for Linux.
