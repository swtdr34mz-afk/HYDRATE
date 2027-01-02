# DURST – changes (called HYDRATE before 2.0.0)

The newest first. Pull requests put their notes under "## Unreleased", each point on one line (the notes go into the
Discord post as they are; `[minor]` / `[major]` on a line for a bigger version step, `<!-- no-announce -->` for no
post), and leave VERSION alone. After the merge into main the release is made by itself (auto-release.yml): it
raises the version, renames "## Unreleased" to it, builds the downloads into the release, and the website and the
Discord post follow.

## Unreleased

## 4.1
- Closing the plugin window while a menu is open no longer risks a crash <!-- no-announce -->

## 4.0
- VOICE LIMIT, from 1 to all 16 voices, for a computer that is short of power: VOICE, page 3, in both layouts. Off as it comes, kept with your project and not with the sound. <!-- no-announce -->
- Switching between 8 and 16 voices, or LOW SPLIT, while notes sound: the voices that go fade out, no clicks. <!-- no-announce -->

## 3.9
- Turning a knob or automating it is smooth now: levels, effects and modulation amounts no longer move in small steps <!-- no-announce -->

## 3.8
- VOICE SPREAD and MASTER VOLUME: the pointer lights up when they are off their default, like on every other knob (all skins)
- Mouse wheel on lists of names (waves, filter types, modes, mod sources and destinations): wheel down is now the next one, the way the menu shows them; values stay wheel up = more

## 3.7
- ORIGINAL skin: the whole panel on one grid - knobs, buttons, displays and names of neighbouring sections stand on the same lines, equal gaps and equal button sizes, nothing squeezed in
- ORIGINAL skin: the ARPEGGIATOR shows each value in a window of its own under the knob, in place of the crowded scales
- ORIGINAL skin: MODULE SELECT with even rows and columns - OSC 3 and RING-NOISE go straight into the mixer line, ENVELOPES and LFOS are named

## 3.6
- New skin ORIGINAL: the very first panel is back - MAIN SYSTEMS, MASTER CONTROL and ARPEGGIATOR side by side, MODULE SELECT as the signal flow, orange print on dark brushed steel - with its chassis, knobs and buttons now made as real 3D models. The SKIN button runs LIQUID - METAL - Y2K - ACID - ORIGINAL; LAYOUT works in it too and is kept on its own
- ARPEGGIATOR (ACID and ORIGINAL): the scales beside the lower knobs no longer touch each other or the next knob
- MOD MATRIX (ACID and ORIGINAL): the source's label no longer sits on its value

## 3.5
- The red dot at modulated knobs is gone again - the knobs look as before

## 3.4
- Fix: right click on the five FILTER knobs opens the MIDI learn / DAW menu. <!-- no-announce -->
- The window opens smaller the first time, so it fits into small screens and FL Studio's frame. <!-- no-announce -->

## 3.3
- MIDI Learn keeps the channel: the same CC on two channels can drive two controls (CH1 CC45 and CH2 CC45); CCs learned before still answer on every channel <!-- no-announce -->
- Fix: a knob turned with the mouse wheel just before the window closes no longer loses its automation in the DAW <!-- no-announce -->

## 3.2
- New: a red dot at every modulated knob shows where the envelope, LFO or macro has it right now, while a note plays - filter ENV 1 / LFO 1 and the whole mod matrix
- New: a knob away from its INIT value has its line in colour, so you see at a glance what makes the sound
- The point in the ENV and LFO pictures glides now instead of stepping

## 3.1
- Display menu and the ACID FILTER CONTROLS swap removed again: the display shows the spectrum, the water moves as before, the bottom row has its fixed layout <!-- no-announce -->

## 3.0
- ACID: a section moved by LAYOUT (e.g. the ARPEGGIATOR down in the filters' place) is no longer cut off - neither on the panel nor in its section zoom

## 2.10
- Display menu: "Water and bubbles move" off now keeps the water level still too, not only the waves and bubbles
- ACID, LAYOUT: FILTER CONTROLS is marked like the other sections - click it to swap it with the ARPEGGIATOR (filters up top); click MODULE SELECT to swap the bottom row's sides

## 2.9
- The envelope picture keeps one scale: turning DECAY, SUSTAIN or RELEASE no longer changes the ATTACK's slope
- Display (LIQUID, METAL, Y2K): the dot letters sit on whole pixels, no more missing dots at some window sizes (Reaper)
- Click the display for its menu: the output as spectrum or as waveform (as ACID shows it), and the water and bubbles moving or still
- ACID, LAYOUT: click the bottom row to put FILTER CONTROL on the right or back on the left

## 2.8
- Fix: knobs and the mouse wheel send the DAW one clean automation move each (no stuck touch, no jagged curve); trackpad scrolling no longer races; the phone remote keeps the order of quick moves. <!-- no-announce -->

## 2.7
- Fix: the window opens again at once - the drawn panel stays ready while the plugin is loaded instead of being drawn anew every time <!-- no-announce -->

## 2.6
- Windows: no longer needs the Visual C++ runtime installed – fixes the plugin not showing up in some DAWs (e.g. Ableton Live on Windows 10). <!-- no-announce -->

## 2.5.27
- Sound: VCM key follow - each voice card now also has its own slight tuning scale, spot on at middle C and a few cents sharp or flat towards the ends of the keyboard, like the expo converters of real voice cards. <!-- no-announce -->

## 2.5.26
- Look: the Ko-fi cup has a rim now. <!-- no-announce -->

## 2.5.25
- New: a small Ko-fi button beside the ? (and "Support me on Ko-fi" in its menu). <!-- no-announce -->
- New: the Mac app has its own icon. <!-- no-announce -->
- Fix: built with JUCE 8.0.15 (window under Wine). <!-- no-announce -->

## 2.5.24
- Filter 1: the resonance gives out towards the very top, as an analogue filter's does - no piercing whistle with cutoff and resonance all the way up. Self-oscillation below 10 kHz plays as before. <!-- no-announce -->

## 2.5.23
- MPC: the pages are drawn again with the panel's current knobs, as on the VST3.

## 2.5.22
- MOD MATRIX: each slot now shows SRC or DEST, so you see what its knob sets - the button under the knob switches between source and destination

## 2.5.21
- New: screen readers (NVDA, JAWS, VoiceOver, Narrator) now read every control: its name, what it does and its value, and you can change it with the arrow keys. <!-- no-announce -->

## 2.5.20
- Fix: a fast swipe on the phone remote could crash the DAW; a wrong key from one device no longer locks out your phone. <!-- no-announce -->
- Fix: program changes no longer click for a moment; MPE no longer switches itself on after a stuck note; MIDI Learn now writes clean automation; a project keeps its patch by name. <!-- no-announce -->
- Fix: two DURST instances with scale quantize could leave notes hanging; the reverse delay no longer glitches at its longest time. <!-- no-announce -->

## 2.5.19
- Fix: presets you moved or deleted (e.g. the Legacy folder) no longer come back on the next start or update. <!-- no-announce -->

## 2.5.18
- MIDI Learn in the plugin itself: right click on a control, "MIDI Learn", move a knob on your controller - works in every DAW (Ableton too) and the Standalone; "Forget MIDI" removes it; saved with the project <!-- no-announce -->

## 2.5.17
- Fixed: old hover-tip texts could stay on screen over the panel after the tip faded out (Windows, e.g. Studio One) until the window was resized. <!-- no-announce -->

## 2.5.16
- HiDPI screens (Cubase on Windows at 150 % or 200 %): the window fits the screen, resize corner included <!-- no-announce -->

## 2.5.15
- Smoother filter knobs (two smoothing stages, so DAW automation and the knob's steps glide without stairs); ADAA (antiderivative anti-aliasing) on the drive: far less aliasing on high notes when driven hard <!-- no-announce -->

## 2.5.14
- MPE now switches itself on as soon as an MPE controller plays (or sends its MPE message) - no setting needed. The MPE switch still forces it on. <!-- no-announce -->

## 2.5.13
- ACID look: the panel is wider, so MASTER CONTROL's display is as wide as in the other looks (and MODULE SELECT gets the room too); the window follows when you switch looks

## 2.5.12
- Fixed: the ACID skin's preset menu shows your preset folders as their own submenus too, as the other skins do

## 2.5.11
- Fixed: the arpeggiator under a DAW cycle loop (Cubase locators): when the playhead jumps back to the loop's start, the arp goes on instead of stopping on one held note

## 2.5.10
- Your own files (presets, settings) now live together in one main folder, Documents/swtdr34mz/<plugin>, instead of a folder per plugin directly in Documents. An existing folder moves in by itself on the first start. <!-- no-announce -->

## 2.5.9
- ENV pages: the envelope picture now draws the attack, decay and release curves as they sound, and a longer stage no longer squeezes the others (time scale in three zoom steps)
- ENV and LFO pages: a live playhead shows where the newest voice (or a free-running LFO) is right now

## 2.5.8
- OSC 1-3 pages: moving a knob after the oscillators (cutoff, resonance, drive, amp, FX ...) now shows the live output in the display for a moment, so the change is visible while you play (reported on Discord)

## 2.5.7
- Your own presets come back: sounds saved in another place (an older name of the plugin's folder, or Documents/AppData when one of them was blocked on a start) are gathered once into your presets, folders included; nothing is overwritten or deleted <!-- no-announce -->

## 2.5.6
- New: the manual is now inside the plugin. "?" → Manual opens it right on the panel, no internet needed (Esc or X closes it). The online manual with pictures is still one click away. <!-- no-announce -->

## 2.5.5
- Lighter on the CPU while playing: the panel now redraws only the displays and LEDs that move instead of the whole window <!-- no-announce -->

## 2.5.4
- Mac: the standalone app no longer crashes when you press "Bluetooth MIDI" in the Audio/MIDI settings - macOS now asks once for Bluetooth access and Bluetooth MIDI devices work <!-- no-announce -->

## 2.5.3
- Your own presets can live in folders now: every subfolder of your preset folder (Bass, Pluck, Pads ...) shows up as its own category in the preset menu <!-- no-announce -->

## 2.5.2
- Arp RATCHET works right away: CHANCE now starts at 100 % (before 0 %, so RATCHET alone did nothing). Saved sounds stay as they are.

## 2.5.1
- ACID skin, LAYOUT: every top section now has its own size - use + / - or the mouse wheel on a section to make it bigger or smaller (e.g. MASTER CONTROL with the big display up to 130%), the other two make room and the bottom row moves down to fit; your layout is kept for every instance, RESET brings back the first one

## 2.5.0
- A fresh start: the factory is now the INIT PATCH plus three SIGNATURE sounds to learn from - Durst Dawn (pad), Brass Monument (poly) and Abyss Bass (bass). DURST is an instrument to learn, not a preset dispenser
- Already had DURST? Your own patches stay right where they are, and the old factory patches are kept for you in Patches/Legacy
- New players get a short welcome card on the first start: start from INIT, learn from the SIGNATURE sounds, share your best sound on Discord - the Preset of the Month ships in the next update

## 2.4.1
- New: VCM (patch menu > VCM): every voice gets its own small, fixed character - a few cents off, a filter a little brighter or darker, a touch louder or quieter - like a real instrument built from voice cards. OFF by default, so existing sounds stay as they are
- New: CLAP version in every download (Windows: put the .clap into C:\Program Files\Common Files\CLAP, Linux: ~/.clap; the Mac installer does it for you)
<!-- no-announce -->

## 2.4.0
- HW LINK: DURST's knobs turn a real ASM Hydrasynth live over MIDI (on the Hydrasynth: System Setup, MIDI, Param RX set to CC). Patch menu → HW LINK: pick the MIDI output and channel, CONNECT, then FOLLOW (every knob you turn) or SEND ALL (the whole sound). WaveScan, mutants, mixer, both filters, envelopes, LFOs, macros, FX, delay, reverb, glide, arp — everything the Hydrasynth's CC chart has.

## 2.3.1
- MPE: switch it on in the patch menu - each note its own pitch bend (48 semitones), pressure (as poly aftertouch) and slide (its CC 74 in the mod matrix); saved with the project

## 2.3.0
 The knobs now follow a real Hydrasynth, measured with C0PYC4T: envelope times, filter 1 cutoff and LFO rate sweep like on the hardware (patches sound as before, only the knob travel changed)

## 2.2.1
- New: LAYOUT (ACID skin) - press LAYOUT and drag MAIN SYSTEMS, ARPEGGIATOR or MASTER CONTROL onto another to swap them; the order stays for every instance, RESET brings back the first one

## 2.2.0
- New: LIVE WAVE - hold a note and the display shows each oscillator as it really plays right now (mutants, scan and sync included); let go and the still picture comes back.
- New: envelope and LFO pictures - open an ENV or LFO page and the display draws its shape, updating as you turn (Smooth and Phase included).
- New: ENV2amt on the AMP page - turn it down and the amp no longer follows ENV 2 but stays open while you hold the key (ENV 2's release still ends the note).
- Fix: clicking the FX preset in the display lists only the presets of that effect, by name, and loads them like the knob does (it showed 0-6 for every effect). (Thanks hypr!)

## 2.1.12
<!-- no-announce -->
- Mac installer: the VST3 now goes into /Library/Audio/Plug-Ins/VST3/SWTDR34MZ (same as P0RT4L); an older copy right in VST3 is removed, so the DAW does not list it twice.

## 2.1.11
- Tests: the click test also moves the drives and the distortion. <!-- no-announce -->

## 2.1.10
- Type a value: Cmd-click (Ctrl-click on Windows/Linux) a knob or fader, type the number (units as shown: k, Hz, ms, s ...) or a switch's setting, Enter. Esc or a click elsewhere closes the box.

## 2.1.9
- Tests: a click test (wave, the effects in and out, a type change, delay and reverb, a cutoff jump while a chord sounds) and a NaN test with every parameter at random run on every build. <!-- no-announce -->

## 2.1.8
- Fix: a note-on that simply comes twice (with one note-off) no longer leaves the note hanging. <!-- no-announce -->

## 2.1.7
- Fix: chord changes written in the DAW keep every note - a note shared by both chords (its new start arriving before the old end) no longer drops out of the arpeggio or gets cut.

## 2.1.6
- Tests: a program change while keys are held is checked on every build (no hanging notes). <!-- no-announce -->

## 2.1.5
- Tests: the amp envelope's longest release is checked on every build. <!-- no-announce -->

## 2.1.4
- New skin ACID: the first panel is back - anthracite brushed steel, aluminium knobs, the signal-flow MODULE SELECT - lit in acid green, with the arpeggiator now in the middle and MODULE SELECT as a screen of its own. It is the look DURST starts in; the SKIN button runs LIQUID - METAL - Y2K - ACID.

## 2.1.3
- Fix: Phone remote times out on some Windows PCs. The QR code could carry the address of Windows' Mobile Hotspot instead of your Wi-Fi. The plugin now picks the Wi-Fi first, and a new Network button in the PHONE panel switches to the next address if your PC has several. (Thanks Mywpmusic for the report!)
- Fix: Fast swipes on the phone remote no longer make a knob jump back and forth on a busy Wi-Fi.

## 2.1.2
- Skins: a SKIN button next to the ? switches the look - LIQUID (the aqua case), METAL (dark brushed steel, white print, white display) and Y2K (violet and chrome, neon pink). Your choice is kept for every DURST.
- The bubbles in the water rise smoothly now (they jumped about with the water level).

## 2.1.1
- Fix: the window opens at the size you left it at again. The screen check from the last update shrank it too eagerly; now it only steps in when the window really would not fit on your screen. (Thanks Mywpmusic for the report!)

## 2.1.0
- A new look, just for fun: DURST as a translucent aqua case from 1998 - liquid chrome knobs, gel buttons, a dripping chrome logo, pools of water with light dancing on their floor.
- There is water inside: it moves while you play and rises with the level, bubbles come up.
- Pixel LCD displays in ice blue, the patch display with a spectrum analyzer of what you play; long patch names scroll.
- Fix: Distort no longer bangs out a very loud burst when you change its preset (or its Tone across the middle) while a note plays - the tone filter jumped by tens of dB. A safety net now also keeps a broken value of any Pre/Post FX from reaching your DAW. (Thanks hypr for the report!)
- Env loops: the top of the range is Infinite, and the DAW and the MPC now say so too (they showed 50).

## 2.0.1
- Fix: the window no longer opens larger than your screen. A fresh install (or a size kept from a bigger screen) now opens at most about 86 % of the screen wide and 78 % high, so the title bar and the resize corner stay in reach - e.g. in Cubase. (Thanks jptoojptoo for the report!)

## 2.0.0
- HYDRATE is now DURST: a new name and a panel of its own, in water and lab glass - turquoise light on dark blue wells.
- The controls are laid out anew: the patch display with its encoder in the middle, the module buttons in groups (sources, mix/filters/amp, envelopes, LFOs, effects), the eight-field control display over its eight knobs, arp, filters and macros below.
- Your projects keep working: the plugin's ids did not change, so a song made with HYDRATE opens with DURST in its place.
- Your own patches are copied from Documents/HYDRATE/Patches to Documents/DURST/Patches the first time.
- Please delete the old HYDRATE plugin (HYDRATE.vst3, .component, .lv2, .app), or the DAW lists the synth twice. The Mac installer removes it by itself.
- MPC: the plugin is called DURST too. Delete the old "swtdr34mz - VST - HYDRATE" folder from the drive.

## 1.5.4
- Fix: sounds no longer lean to the left or wander from left to right with WIDTH up. In Rotate and Alter the first note now sits in the middle and the next ones spread to both sides, so a single note stays centred and a chord stays balanced. (Thanks MichealW WA for the report!)
- Fix: the Pan delay's echoes bounce at one level - it used to pull to the left.
- Five factory patches centred (Glass Cathedral, Neon Cascade, Silk Orchestra, Vox Machina, Harmonic Tides).

## 1.5.3
<!-- no-announce -->
- New names, same sounds: the mutant mode PW-Wobb and the presets Durst Dawn, Durst Strings, Unison Durst, Bit Durst.

## 1.5.2
- Larger print on the panel: knob and section legends, the arpeggiator's lists and the displays are easier to read, also on a 1080p screen.

## 1.5.1
<!-- no-announce -->
Fix: the phone remote connects at once - a phone browser's spare connections no longer hold it up, so no more scanning the QR code twice. The PHONE panel now says that Windows and the phone each ask once about network access.

## 1.5.0
New: TOOLTIPS. Hold the mouse over any knob, fader or button: its name and one line on what it does (the same words as in the new manual). New: the ? button: it opens the manual, and switches the tooltips off and on again (for all swtdr34mz plugins at once).

## 1.4.1
Fix: the Compressor in PRE-FX / POST-FX. Picking it as the FX type now starts it from proper settings (4:1, -18 dB, 10 ms / 120 ms, side chain off, fully wet). Before, it took over the values the previous effect had left, which turned it into a BPM-synced ducker with +6 dB - the pumping, scuffed sound. The same now holds for every FX type you pick, on the MPC too. The compressor's Output also shows in dB now.

## 1.4.0
New: PHONE REMOTE. Click PHONE beside the display (above MACRO ASSIGN), switch it on and scan the QR code with your phone (same Wi-Fi). The phone gets the eight macros and their buttons, both filters, envelopes 1 and 2, delay and reverb, arp and glide, PANIC and the patches - nothing to install. Windows may ask once about network access: allow it for private networks.
New: your own phone page: tap EDIT on the phone to choose what is on it - hide controls, add any other control of the plugin, move and rename them, pick knob, fader or list and make your own tabs. Saved on this computer; DEFAULT brings the original page back.

## 1.3.3
New: a Mac installer. Download HYDRATE-1.3.3-macOS.pkg, double-click it, and the VST3, the AU and the standalone app
go into the right folders - no Terminal and no xattr step any more. The first time, macOS asks once: System Settings ->
Privacy & Security -> Open Anyway. Also new: a user guide (docs/guide) - getting started, the panel, patches and
troubleshooting. Both contributed by Adrian Dantas (github.com/adriandantas) - thank you!

## 1.3.2
Easier to read: the panel's legends and the keys' names are a quarter larger.

## 1.3.1
New: section zoom. Click a section's name (SETUP, MAIN SYSTEMS, MASTER CONTROL, ARPEGGIATOR, FILTER CONTROLS,
MODULE SELECT) and that section fills the window, sharp and fully playable - great on small screens and laptops.
The X, ESC, a click beside it or on its name again brings back the whole panel.

## 1.3.0
Sharing sounds made easy: the SAVE window has two new buttons.
- **Folder** opens the folder with your own patches in Explorer, Finder or the file manager.
- **Import...** takes in patches from someone else: pick one or more `.hydrate` files, or a `.zip` of them. They show up in the list right away; a patch you already have is not replaced.

## 1.2.2
After saving a sound of your own, the plugin now stays on it (before, Cubase, FL Studio and other VST3 hosts switched to another patch, so the new one had to be loaded again).

## 1.2.1
Ten new showcase sounds at the top of the list: Hydra Dawn, Glass Cathedral, Abyss Bass, Neon Cascade, Silk Orchestra,
Sync Viper, Vox Machina, Harmonic Tides, Brass Monument and Phase Keys. Each one has four macros, plays with mod wheel,
aftertouch and velocity, and has its own effects. All of them play at the same loudness.
MPC: at the start you now hear the sound whose name is shown (before, it said Liquid Glass but played INIT).

## 1.2.0
New: HYDRATE for the MPC (MPC XL, Live III and the 32-bit MPCs, OS 3.10.1 or newer). The same engine as the plugin,
six touch pages in the HYDRATE look (OSC, MUTANT, FILTER, ENV, MOD, FX/ARP) with the Q-Links on every page, the 31
factory patches as programs, 8 or 16 voices, ECO or HIGH.

## 1.1.5
New: HYDRATE for Linux - VST3, LV2 and a standalone app (64-bit, built on Ubuntu 22.04). Checked with pluginval like the Windows version.

## 1.1.4
The window opens as large as you left it - also after closing and reopening the DAW (before, it always came
back at the smallest size). A new instance starts at the size you used last.
New: HYDRATE for the Mac - VST3, AU and a standalone app (Apple Silicon and Intel).

## 1.1.3
User patches: SAVE fixed. The save window now opens inside the plugin (before, it could open hidden behind the
DAW's plugin window, so nothing got saved). If Windows keeps apps out of the Documents folder, patches are saved in
AppData/HYDRATE/Patches instead. The display shows "SAVED: name" (or "SAVE FAILED").
The Windows download now holds only the VST3 plugin (no standalone .exe), against false Windows Defender alarms.

## 1.1.2
RANDOM button fixed: every press gives a new, playable sound (SHIFT + RANDOM on a module page: only that module).
INIT, BROWSE and the value menus now open inside the plugin window.

## 1.1.1
Right click on any control opens your DAW's menu for it (MIDI Learn, automation); a right click never changes a value.

## 1.1.0
New VOICE SPREAD knob (stereo width, slight detune and filter variation per voice) and LOW SPLIT (play a key to set
the split: below it a mono bass voice, above it the patch). Main Systems section tidied up.

## 1.0.0
First release.
