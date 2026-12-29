# SCHULTZ – changes

The newest first. Pull requests put their notes under "## Unreleased", each point on one line (the notes go into the
Discord post as they are; `[minor]` / `[major]` on a line for a bigger version step, `<!-- no-announce -->` for no
post), and leave VERSION alone. After the merge into main the release is made by itself (auto-release.yml): it
raises the version, renames "## Unreleased" to it, builds the downloads into the release, and the website and the
Discord post follow.

## Unreleased

## 2.0
- Fix: closing the window while the save dialog is open no longer crashes the DAW <!-- no-announce -->

## 1.9
- Turning a knob or automating it is smooth now: levels, effects and modulation amounts no longer move in small steps <!-- no-announce -->

## 1.8
- Windows: dragging the window's corner is smooth again. One picture is stretched, and drawn sharp the moment you stop. <!-- no-announce -->

## 1.7
- The panel is kept as one picture; the display and the LEDs are only drawn when they change. <!-- no-announce -->
- Windows: the open window needs less CPU while knobs move, by automation or MIDI. It looks the same as before. <!-- no-announce -->

## 1.6
- The window opens smaller the first time: at most 70 % of the screen, so it fits inside a DAW's own frame; a size you have set yourself stays as it is <!-- no-announce -->

## 1.5
- MIDI Learn keeps the channel: the same CC on two channels can drive two controls (CH1 CC45 and CH2 CC45); CCs learned before still answer on every channel <!-- no-announce -->
- Fix: a knob turned with the mouse wheel just before the window closes no longer loses its automation in the DAW <!-- no-announce -->

## 1.4
- Sound: a new filter core - the resonance now sings exactly where CUTOFF says, at every QUALITY (up to 1.8 semitones sharp before when opened far), and keeps its level up high; your sounds keep their character. <!-- no-announce -->

## 1.3
- New: the preset menu opens your sound folder (Explorer, Finder or file manager) and imports sounds: .schultz files or a .zip of them. <!-- no-announce -->

## 1.2
- Fix: knobs and the mouse wheel send the DAW one clean automation move each (no stuck touch, no jagged curve); trackpad scrolling no longer races; the phone remote keeps the order of quick moves. <!-- no-announce -->

## 1.1
- Fix: the window opens again at once - the drawn panel stays ready while the plugin is loaded instead of being drawn anew every time <!-- no-announce -->

## 1.0
- Version 1.0: version numbers are now the same scheme across all plugins. <!-- no-announce -->

## 0.8
- Windows: no longer needs the Visual C++ runtime installed – fixes the plugin not showing up in some DAWs (e.g. Ableton Live on Windows 10). <!-- no-announce -->

## 0.7.15
- Look: the Ko-fi cup has a rim now. <!-- no-announce -->

## 0.7.14
- New: a small Ko-fi button beside the ? (and "Support me on Ko-fi" in its menu). <!-- no-announce -->
- New: the Mac app has its own icon. <!-- no-announce -->
- Fix: built with JUCE 8.0.15 (window under Wine). <!-- no-announce -->

## 0.7.13
- Filter: the resonance gives out towards the very top, as an analogue filter's does - no piercing whistle with CUTOFF and RESONANCE all the way up. Self-oscillation below 10 kHz plays as before. <!-- no-announce -->

## 0.7.12
- Fix: a fast swipe on the phone remote could crash the DAW; a wrong key from one device no longer locks out your phone. <!-- no-announce -->
- Fix: program changes no longer click for a moment; MPE no longer switches itself on after a stuck note; MIDI Learn now writes clean automation; a project keeps its program by name. <!-- no-announce -->

## 0.7.11
- Fix: presets you moved or deleted (e.g. the Legacy folder) no longer come back on the next start or update. <!-- no-announce -->

## 0.7.10
- Sound: more analogue - the oscillators drift slower and smoother like real VCOs (a gentle wander instead of a wobble). <!-- no-announce -->

## 0.7.9
- MIDI Learn in the plugin itself: right click on a control, "MIDI Learn", move a knob on your controller - works in every DAW (Ableton too) and the Standalone; "Forget MIDI" removes it; saved with the project <!-- no-announce -->

## 0.7.8
- Fixed: old hover-tip texts could stay on screen over the panel after the tip faded out (Windows, e.g. Studio One) until the window was resized. <!-- no-announce -->

## 0.7.7
- SysEx import removed: this is an instrument of its own, not an emulator of the hardware. Programs you imported before stay with your own programs <!-- no-announce -->

## 0.7.6
- HiDPI screens (Cubase on Windows at 150 % or 200 %): the window fits the screen, resize corner included <!-- no-announce -->

## 0.7.5
- Your own files (presets, settings) now live together in one main folder, Documents/swtdr34mz/<plugin>, instead of a folder per plugin directly in Documents. An existing folder moves in by itself on the first start. <!-- no-announce -->

## 0.7.4
- Your own presets come back: sounds saved in another place (an older name of the plugin's folder, or Documents/AppData when one of them was blocked on a start) are gathered once into your presets, folders included; nothing is overwritten or deleted <!-- no-announce -->

## 0.7.3
- New: the manual is now inside the plugin. "?" → Manual opens it right on the panel, no internet needed (Esc or X closes it). The online manual with pictures is still one click away. <!-- no-announce -->

## 0.7.2
- Mac: the standalone app no longer crashes when you press "Bluetooth MIDI" in the Audio/MIDI settings - macOS now asks once for Bluetooth access and Bluetooth MIDI devices work <!-- no-announce -->

## 0.7.1
- Your own presets can live in folders now: every subfolder of your preset folder (Bass, Pluck, Pads ...) shows up as its own category in the preset menu <!-- no-announce -->

## 0.7.0
- A fresh start: the factory is now the INIT PATCH plus three SIGNATURE sounds to learn from - PARA PAD (pad), PARA STAB (poly) and SCHULTZ BASS (bass). SCHULTZ is an instrument to learn, not a preset dispenser
- Already had SCHULTZ? Your own presets stay right where they are, and the old factory presets are kept for you as the bank LEGACY (Presets/Legacy)
- New players get a short welcome card on the first start: start from INIT, learn from the SIGNATURE sounds, share your best sound on Discord - the Preset of the Month ships in the next update

## 0.6.1
- Fix: knobs and caps are fully solid - nothing shows through them anymore.

## 0.6.0
- The front is back to the rack look of the first versions (with the fader section under it), with cyan LEDs and display. Everything added since stays: the saved window size, STORE and the views, PHONE, tooltips, typing a value.
- The ? now sits right beside PHONE.

## 0.5.12
<!-- no-announce -->
- Mac installer: the VST3 now goes into /Library/Audio/Plug-Ins/VST3/SWTDR34MZ (same as P0RT4L); an older copy right in VST3 is removed, so the DAW does not list it twice.

## 0.5.11
- Fix: no more hanging notes when you change the program while holding keys (e.g. to a program with the arpeggiator or unison on, or back). Letting go of the keys now always ends the notes.

## 0.5.10
- Tests: a click test (wave, the effects in and out, a cutoff jump while a chord sounds) and a NaN test with every parameter at random run on every build. <!-- no-announce -->

## 0.5.9
- Type a value: Cmd-click (Ctrl-click on Windows/Linux) a knob or fader, type the number (units as shown: k, Hz, ms, s ...) or a switch's setting, Enter. Esc or a click elsewhere closes the box.

## 0.5.8
- Fix: chord changes written in the DAW keep every note - a note shared by both chords (its new start arriving before the old end) no longer drops out of the arpeggio or gets cut.

## 0.5.7
- Tests: the amp envelope's longest release is checked on every build. <!-- no-announce -->

## 0.5.6
- The display now also shows what you turn on a MIDI controller (MIDI learn) or what host automation moves: name and value, just like turning a knob with the mouse.

## 0.5.5
- Fix: Phone remote times out on some Windows PCs. The QR code could carry the address of Windows' Mobile Hotspot instead of your Wi-Fi. The plugin now picks the Wi-Fi first, and a new Network button in the PHONE panel switches to the next address if your PC has several. (Thanks Mywpmusic for the report!)
- Fix: Fast swipes on the phone remote no longer make a knob jump back and forth on a busy Wi-Fi.

## 0.5.4
- Behind the scenes: new versions now go out by themselves once a change is merged. <!-- no-announce -->

## 0.5.3
- Fix: the window opens at the size you left it at again. The screen check from the last update shrank it too eagerly; now it only steps in when the window really would not fit on your screen. (Thanks Mywpmusic for the report!)

## 0.5.2
The car radio moves on to the late 90s: a piano-black gloss faceplate with a chrome wave, a multi-colour display (amber dot matrix, blue icons, a green-to-red spectrum), glossy pill keys, a black volume-style DATA knob in chrome with a ring of blue segments showing the value. Everything works as in 0.5.0.

## 0.5.1
- Fix: the window no longer opens larger than your screen. A fresh install (or a size kept from a bigger screen) now opens at most about 86 % of the screen wide and 78 % high, so the title bar and the resize corner stay in reach - e.g. in Cubase. (Thanks jptoojptoo for the report!)

## 0.5.0
New look: SCHULTZ's front is now a 1990s car radio of its own - a wide backlit LCD, six preset keys, a big DATA knob.
- The LCD shows the row (BAND), the program number, the sound's name in dot matrix (long names scroll like RDS text), the row's six parameters with their values and bars, status icons and a little spectrum of the sound.
- Keys 1-6 pick a parameter, the DATA knob turns it; BAND picks the row (OSC, LFO/MIX, ENV 1/2, MOD, ARP/GLB, VCF/VCA), F the second parameter of each column. SEEK steps through the programs, DISP lists them, MEMO saves.
- In the LCD directly: click a column, drag it, wheel, double-click to reset; right-click (and on the knob) opens the DAW's menu for MIDI Learn.
- The fader section in the new colours. The sound, the presets and your projects are unchanged.

## 0.4.1
- Fixed: clicks when you play new keys while the last ones are still sounding (in their release or held). With the envelope trigger SINGLE 1 or RETRIG 1 the envelopes start from zero - they jumped there at once; now they glide down in about 2 ms first. Most audible in PARA chords (PARA STRINGS), NOISE SWEEP and DRONE. Thanks to Whatever Was I Thinking for the recordings.

## 0.4.0
- More of the Pulse's soul: saw, square and triangle now follow recordings of a real Waldorf Pulse (thanks to Gonzini Gonz for recording every waveform from C-1 to C5).
- The saw dips after each reset and the square tops bow, like the hardware's output stage (a bass lift below about 90 Hz with a gentle low cut). Basses get a bit more weight.
- The levels match the hardware: the square is as loud as the saw (half its height), the triangle about 4 dB louder - so it now drives the mixer sooner, as on the Pulse.
- The triangle carries the Pulse's small step at its lower tip (a touch of second harmonic); the saw loses its old made-up curve.

## 0.3.3
- Larger print in the palette under the rack: the fader names and the LED lists are easier to read, also on a 1080p screen.

## 0.3.2
<!-- no-announce -->
Fix: the phone remote connects at once - a phone browser's spare connections no longer hold it up, so no more scanning the QR code twice. The PHONE panel now says that Windows and the phone each ask once about network access.

## 0.3.1
- Banks in their own folders: a loaded .syx / .mid with several sounds becomes a bank - a folder of its own in Documents/SCHULTZ/Presets, its own group in the sound list (counted 01, 02 ... as on the hardware). Your own sounds stay under USER. Loading the same file again replaces the bank instead of doubling it. Any folder you make in Presets shows up as a bank too.
- Fixed: after loading more sounds, the new ones could not be picked until the plugin was opened again (it jumped back). The DAW's program list now holds the factory sounds only and never changes size; your sounds and banks are in SCHULTZ's own list.
- A project remembers its sound by name, so it finds it again even after banks were added.

## 0.3.0
New: TOOLTIPS. Hold the mouse over any knob, fader or button: its name and one line on what it does (the same words as in the new manual). New: the ? button: it opens the manual, and switches the tooltips off and on again (for all swtdr34mz plugins at once).

## 0.2.0
New: PHONE REMOTE. Click PHONE on the rack (right of the encoders), switch it on and scan the QR code with your phone (same Wi-Fi). The phone gets the filter, both envelopes, the mix as faders, the arpeggiator, portamento, ALL OFF and the programs - nothing to install. Windows may ask once about network access: allow it for private networks.
New: your own phone page: tap EDIT on the phone to choose what is on it - hide controls, add any other control of the plugin, move and rename them, pick knob, fader or list and make your own tabs. Saved on this computer; DEFAULT brings the original page back.

## 0.1.3
<!-- no-announce -->
New: a Mac installer (.pkg). Double-click it and the VST3, the AU and the standalone app go into the right folders - no copying and no Terminal (xattr) step any more. The first time, macOS asks once: System Settings -> Privacy & Security -> Open Anyway. Under Customize you can leave parts out.
Based on the installer Adrian Dantas (github.com/adriandantas) built for HYDRATE - thank you!

## 0.1.2
- Larger print on the front's parameter matrix, its source and destination tables, and on the faders' and lists' names, easier to read (users found it too small). For the smallest print the RACK view and A+ make the front as large as you like.

## 0.1.1
- A bar above the front: program back / next, the program list, STORE (saving was hidden behind Shift + Store before), size A- / A+.
- Hardware sounds: LOAD .SYX / .MID reads program dumps (one sound is played right away, a bulk becomes USER presets); SAVE AS .SYX writes the sound as a program dump; dumps arriving over MIDI are played too.
- Three views: FULL, RACK (only the original front) or FADERS (only the faders, can be made much bigger); each keeps its own size, up to 200 %.
- Bigger print in the fader section.
- DRIVE BASS rebuilt: two saws an octave apart, warmer grit instead of the thin buzz.
- New sounds: SWEEP BASS (held bass for filter sweeps), SYNC SCREAM (sync lead), XMOD METAL (cross-mod metal) and PARA SAWS (chords through one filter) - 36 factory sounds now.

## 0.1.0
- First version: a mono synth after a German 2U rack mono synth of 1996, with its front panel and its parameter matrix - six rows, six endless encoders (the first one red), Mode and Shift, the 3-digit LED display, the mod table in the orange oval.
- Three oscillators: pulse with PW, saw and triangle; OSC 2 with cross modulation, sync to OSC 3 and keytrack on/off; pink noise; a mixer that overdrives the filter from about 40.
- One self-oscillating 24 dB ladder filter with keytrack, ENV 1 and velocity, plus a cutoff modulation with its own source.
- Two envelopes with keytrack and four trigger modes, LFO 1 (five shapes, three of them also clock-synced), LFO 2 with delay, pitch modulation and four mod units with 16 sources and 16 destinations.
- Portamento (normal or fingered), an arpeggiator (off / on / hold, 1-10 octaves, note values and 16 rhythms, up / down / alt / random and assign) and a PARA mode for up to 8 keys.
- Below the front a fader section (as on JD-NEIN) with every parameter at hand: faders, LED lists and small displays for the long lists (sources, destinations, clock), in colour-coded sections.
- MIDI CC 74 moves the cutoff around the knob; right-click on any encoder or parameter for the DAW's menu (MIDI Learn).
- 32 factory sounds: basses, leads, PARA chords, arps, FX and drums.
- VST3 for Windows, VST3 / AU / Standalone for the Mac, VST3 / LV2 / Standalone for Linux.
