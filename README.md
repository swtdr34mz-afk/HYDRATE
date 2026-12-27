# DURST

A wave-morphing polysynth in the manner of the ASM **Hydrasynth**, as a **VST3** for Windows and the Mac, an
**AU** and a **standalone app** for the Mac, and as a plugin for the **Akai MPC** (see
[mpc/plugin/README.md](mpc/plugin/README.md)). 8 or 16 voices (switchable). By **swtdr34mz**.

Unofficial: not made, endorsed or supported by Ashun Sound Machines. The waves, filters, effects, phrases and
factory patches are DURST's own, built after the Hydrasynth's architecture as its owner's manual (2.2.0)
describes it.

**DURST was called HYDRATE until 2.0.0.** Projects and your own patches keep working: the plugin's ids did not
change, and the patches in Documents/HYDRATE/Patches are copied to Documents/DURST/Patches on the first start. The
Mac installer removes the old HYDRATE files; on Windows and Linux, delete `HYDRATE.vst3` (and `HYDRATE.lv2`) by hand,
or the DAW lists the synth twice.

![DURST](docs/panel.png)

**[User guide](docs/guide/README.md)**: getting started, the panel, patches, troubleshooting.

## Download

[Actions](https://github.com/swtdr34mz-afk/HYDRATE/actions) → the newest green run → **Artifacts** at the bottom:
`DURST-Windows`, `DURST-macOS` (a GitHub sign-in is needed for artifacts). The
[releases](https://github.com/swtdr34mz-afk/HYDRATE/releases/latest) carry the same files. On the Mac,
`DURST-<version>-macOS.pkg` is the installer: it puts the VST3, the AU and the app in place, no Terminal needed (see
[Installing on the Mac](#installing-on-the-mac)).

## Installing on the Mac

macOS 10.13 or newer, Apple Silicon and Intel. With the installer (recommended, no Terminal needed):

1. Download `DURST-<version>-macOS.pkg` (for example `DURST-1.3.3-macOS.pkg`) from the [latest release](https://github.com/swtdr34mz-afk/HYDRATE/releases/latest)
   and double-click it.
2. The installer is not signed by Apple. If the Mac says it cannot check the file: click *Done*, open
   *System Settings → Privacy & Security*, choose *Open Anyway* next to the .pkg and enter your password.
   (Up to macOS 14, a right-click on the file → *Open* is enough.)

- **Tooltips:** hold the mouse over a control: its name and one line on what it does. The **?** opens the manual and switches the tooltips off and on (for all swtdr34mz plugins).
3. Follow the steps. As the destination, choose *Install for all users of this computer* or *Install for me only*;
   under *Customize* you can leave out the VST3, the AU or the app.
4. Restart your DAW or let it scan its plugins again. DURST is under the instruments, maker swtdr34mz. In Ableton
   Live, turn on *Settings → Plug-Ins → Use VST3 Plug-in System Folders*.

Where the files go:

| | all users | only for me |
|---|---|---|
| VST3 | `/Library/Audio/Plug-Ins/VST3/DURST.vst3` | `~/Library/Audio/Plug-Ins/VST3/DURST.vst3` |
| AU | `/Library/Audio/Plug-Ins/Components/DURST.component` | `~/Library/Audio/Plug-Ins/Components/DURST.component` |
| App | `/Applications/DURST.app` | `~/Applications/DURST.app` |

A new version: run the new installer over the old one, it replaces it. To remove DURST, delete the three files. If
you copied DURST into another folder by hand before, delete that old copy, or the DAW finds DURST twice.

By hand (without the installer): unpack the `.tar.gz`, copy `DURST.vst3` to `~/Library/Audio/Plug-Ins/VST3/` and
`DURST.component` to `~/Library/Audio/Plug-Ins/Components/`. Then run once in the Terminal:
```
xattr -cr ~/Library/Audio/Plug-Ins/VST3/DURST.vst3 ~/Library/Audio/Plug-Ins/Components/DURST.component
```
`DURST.app` is the standalone app.

## Installieren (kurz auf Deutsch)

**Windows (Cubase, FL Studio, ...):**
1. Zip entpacken.
2. Den Ordner `DURST.vst3` nach `C:\Program Files\Common Files\VST3\` kopieren.
3. Cubase starten (oder *Studio → VST-PlugIn-Manager → Aktualisieren*). DURST steht unter den Instrumenten,
   Hersteller swtdr34mz.

**Mac (Ableton, Logic, Bitwig, ...):** macOS 10.13 oder neuer, Apple Silicon und Intel.

Mit dem Installer (empfohlen, ohne Terminal):
1. `DURST-<Version>-macOS.pkg` (z. B. `DURST-1.3.3-macOS.pkg`) aus dem [neuesten Release](https://github.com/swtdr34mz-afk/HYDRATE/releases/latest) laden
   und doppelklicken.
2. Der Installer ist nicht von Apple signiert. Meldet der Mac, er könne die Datei nicht prüfen: *Fertig* klicken, dann
   *Systemeinstellungen → Datenschutz & Sicherheit*, unten bei der .pkg-Datei *Trotzdem öffnen* wählen und das
   Passwort eingeben. (Bis macOS 14 reicht: Rechtsklick auf die Datei → *Öffnen*.)
3. Den Schritten folgen. Beim Ziel *Für alle Benutzer* oder *Nur für mich* wählen; unter *Anpassen* lassen sich VST3,
   AU und App einzeln abwählen.
4. Die DAW neu starten oder ihre Plugins neu scannen lassen. DURST steht unter den Instrumenten, Hersteller
   swtdr34mz. In Ableton Live dazu unter *Einstellungen → Plug-Ins* die VST3-Systemordner einschalten.

Dort liegt danach:

| | für alle Benutzer | nur für mich |
|---|---|---|
| VST3 | `/Library/Audio/Plug-Ins/VST3/DURST.vst3` | `~/Library/Audio/Plug-Ins/VST3/DURST.vst3` |
| AU | `/Library/Audio/Plug-Ins/Components/DURST.component` | `~/Library/Audio/Plug-Ins/Components/DURST.component` |
| App | `/Applications/DURST.app` | `~/Applications/DURST.app` |

Neue Version: den neuen Installer einfach darüber laufen lassen, die alte wird ersetzt. Entfernen: die drei Dateien
löschen. Wer DURST früher von Hand in einen anderen Ordner kopiert hat, löscht diese alte Kopie, sonst findet die DAW
DURST doppelt.

Von Hand (ohne Installer): die `.tar.gz` entpacken, `DURST.vst3` nach `~/Library/Audio/Plug-Ins/VST3/` und
`DURST.component` nach `~/Library/Audio/Plug-Ins/Components/` kopieren. Dann einmal im Terminal:
```
xattr -cr ~/Library/Audio/Plug-Ins/VST3/DURST.vst3 ~/Library/Audio/Plug-Ins/Components/DURST.component
```
`DURST.app` ist die Standalone-App.

Eigene Patches (SAVE) landen in `Dokumente/DURST/Patches` (wenn Windows den Ordner sperrt: in AppData).

**Linux (Bitwig, Reaper, Ardour, ...):** Die `.tar.gz` entpacken. `DURST.vst3` nach `~/.vst3/` kopieren, `DURST.lv2` nach `~/.lv2/`. Die App `DURST` startet auch ohne DAW. 64 Bit, gebaut auf Ubuntu 22.04.

## What it has

- **Three oscillators** per voice with **219 waves** in the Hydrasynth's 34 groups (Classic, Pulse, Horizon …
  SquRoo, Harmon), band-limited at every pitch. Osc 1 and 2: **WaveScan** through a list of up to eight waves
  (OFF, Silence). Semi, Cents, Keytrack, **BitRedux**.
- **Four Mutants** (two in series after osc 1 and after osc 2), each **FM-Lin** (Sine, Triangle, Osc 1-3, Ring,
  Noise, Mutant 1-4 as source), **WavStack**, **OSC Sync** (Ratio, Window), **PW-Orig**, **PW-Sqeez**, **PW-Wobb**
  (eight Warp points), **Harmonic**, **PhazDiff**; Ratio 0.25-64, Depth, Feedback 0-150 %, Dry/Wet.
- **Ring-Noise**: ring modulator (two of eight sources, Depth), noise in seven colours.
- **Mixer**: level, pan and filter ratio for each source; filters in **Series** or **Parallel**.
- **Filter 1**: 16 types (LP Ldr12/24, LP Fat12/24, LP Gate, LP/HP MS20, LP/BP/HP 3-Ler, LP/BP/HP Stn12, LP 1 Pole,
  LP 8 Pole, Vowel with Control and Vowel Order), Drive pre/post. **Filter 2**: 12 dB state-variable, morphing
  LP-BP-HP or LP-Notch-HP. Both stereo, with ENV 1, LFO 1, Vel Env and Keytrack.
- **Amp** (ENV 2, LFO 2, velocity, level), **5 DAHDSR envelopes** (curves, loop, BPM sync, quantize, legato, reset,
  freerun, four trigger sources, tap), **5 LFOs** (11 waves, 64-step Step LFO with SemiLock, BPM sync, Poly /
  Single / Off, delay, fade, phase, smooth, quantize, one-shot and step advance), vibrato on the mod wheel.
- **Mod Matrix** with 32 slots (the manual's sources and destinations, MIDI CCs too), **8 Macros** with 8
  destinations each (knob depth and button value).
- **Voice**: Poly, Mono / MonoLo / MonoHi, Unison / UnisonLo / UnisonHi (Density, Detune), Stereo Mode and Width,
  Analog Feel, Random Phase, **Warm Mode**, Snap, Glide / Glissando, 38 scales with Key Lock, Sustain / Sostenuto /
  Mod Only, VoiceMod.
- **Arpeggiator**: Up, Down, Up/Dn, Up & Dn, Order, Random, Chord, Phrase (64), octave modes, Ratchet, Chance,
  Swing, Gate, Length, Step Offset, Latch, Clock Lock; follows the DAW's tempo (HOST SYNC).
- **Effects**: Pre-FX and Post-FX (Chorus, Flanger, Rotary, Phaser, Lo-Fi, Tremolo, EQ, Compressor, Distort, with
  their presets), Delay (Basic Mono / Stereo, Pan, LRC, Reverse), Reverb (Hall, Room, Plate, Cloud; Freeze).
- **8 or 16 voices** (SETUP), **VOICE LIMIT** (VOICE, page 3: never more than 1 .. 15 at once, less CPU), **QUALITY** HIGH (voices at 2x the rate) or ECO.
- **VOICE SPREAD** (SETUP, beside MASTER VOLUME): spreads the voices across the stereo field, with a little detune
  (up to ±7 cents) and filter variation per note. Saved with the project, not the patch.
- **RANDOM** (PATCH): every press a new sound - wave, mutants, filters, envelopes, LFOs and four mod
  slots in musical ranges, checked to be audible and at the level of the factory sounds. With SHIFT on a module page
  only that module is randomized. **INIT** opens a menu (the whole patch or the open module).
- **LOW SPLIT** (SETUP): switch it on and play a key: everything below that key plays one mono bass voice of
  its own (legato, last note), the keys from there up play the patch as usual (also through the arp). The split note
  shows in the display. Press again to switch it off.

## The panel

**MODULES** opens a module's pages in the **CONTROL** display, the eight knobs under it turn the eight fields,
**PAGE** turns the pages (or press the module's button again), the button above each knob does what the field's
button does (Edit…, on/off, Tap). **HOME** shows the macros,
**VOICE**, **MACRO ASSIGN**, **MOD MATRIX** and the arp's **EDIT** their pages. In the mod matrix a field's button
switches its knob between source and destination. **FILTER** works on Filter 1 or Filter 2, **MACROS** has the
eight macros with their names and buttons.

Mouse: drag a knob up / down (Shift: fine), the wheel turns it, a double-click resets it; a click on a display
field opens its list (waves by group, sources, destinations, types). The SELECT encoder and ◀ ▶ step through the
patches, BROWSE lists them by category.

**Section zoom:** click a section's name (SETUP, PATCH, MODULES, CONTROL, ARP, FILTER,
MACROS) and that section fills the window, sharp and fully playable. The X, ESC, a click beside it or on its
name again brings the whole panel back. Drag the window's corner for the panel's overall size (it is remembered).

## Phone remote

**PHONE** (in the column beside the display, above MACRO ASSIGN): switch it on and scan the QR code with your phone
(same Wi-Fi). The phone gets the eight macros and their buttons, both filters, envelopes 1 and 2, delay and reverb,
detune and width, arp on / latch / mode / division, glide, PANIC and the patches (< >). Nothing to install; *New link*
makes old codes stop working. Windows may ask once about network access: allow it for private networks.
**EDIT** on the phone makes it your own page: hide controls, add any other control of the plugin, move and rename them, pick knob / fader / list and make your own tabs (saved on this computer; **DEFAULT** brings the original back).

## Building

```
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```
JUCE 8 comes from GitHub. The Mac installer from that build: `packaging/macos/build_pkg.sh` (makes
`DURST-macOS.pkg`; `INSTALLER_IDENTITY` signs it). The engine's tests: `cmake -S tests -B build-tests && cmake --build build-tests &&
build-tests/engine_tests`.

## License

MPL-2.0. Fonts: Fira Sans and Anonymous Pro (SIL OFL, see `fonts/`).
