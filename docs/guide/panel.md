# The panel

[User guide](README.md) › The panel

DURST's window has seven sections, each with its name at the top left: SETUP, PATCH, MODULES, CONTROL, ARP,
FILTER and MACROS. (Until 2.0.0 DURST was called HYDRATE and had another panel; the sounds and controls are the same.)

- [Using the mouse](#using-the-mouse)
- [Section zoom and window size](#section-zoom-and-window-size)
- [SETUP](#setup)
- [PATCH](#patch)
- [CONTROL](#control)
- [MODULES](#modules)
- [FILTER](#filter)
- [ARP](#arp)
- [MACROS](#macros)

## Using the mouse

| To | Do this |
|---|---|
| Turn a knob or an encoder | Drag it up or down. |
| Turn it in fine steps | Hold **Shift** while you drag. |
| Turn it a step at a time | Use the mouse wheel on it (with **Shift**: finer). |
| Set it back to its default | Double-click it. |
| Pick a value from a list | Click the field in the display (waves by group, mod sources, destinations, filter types …). |
| Use the DAW's menu for a control | Right-click it: your DAW's menu for that parameter opens (automation, MIDI learn …). A right click never changes a value. |

## Section zoom and window size

Click a section's name (SETUP, PATCH, MODULES, CONTROL, ARP, FILTER or MACROS) and that
section fills the window. It stays sharp and you can play it as usual. This helps on small screens and laptops.

To see the whole panel again: click the **X**, press **Esc**, click beside the section, or click its name again.

To make the whole window larger or smaller, drag its bottom-right corner. DURST remembers the size: the next
DURST you open has it too.

## SETUP

![SETUP](img/setup.jpg)

| Control | What it does |
|---|---|
| **8 VOICES / 16 VOICES** | How many notes can play at the same time. More voices can use more CPU when you play many notes. |
| **ECO / HIGH** | Sound quality. HIGH runs the voices at twice the sample rate (more CPU). ECO runs them at the sample rate and saves CPU. |
| **HOST SYNC** | On (lit, the default): DURST's tempo is the DAW's tempo. Off: it is the arpeggiator's TEMPO knob. The tempo drives the arpeggiator and everything set to BPM sync (LFOs, envelopes, vibrato, delay, effects). |
| **PANIC** | Stops every note at once (for a note that hangs). |
| **LOW SPLIT** | Splits the keyboard. See below. |
| **VOICE SPREAD** | Spreads the voices across the stereo field, with a little detune (up to ±7 cents) and a little filter variation for each note. At 0 it is off. |
| **MASTER VOLUME** | DURST's output level. |

The VOICES PLAYING lights show which voices are playing. These settings are saved with the DAW project, not with the
patch: a new patch keeps your volume, spread and voices.

**LOW SPLIT:** press it, then play a key: the button blinks and the patch display shows `SPLIT: PLAY KEY` until you
do. That key is the split point. The keys below it play one mono bass voice (legato, last note wins); the keys from
there up play the patch as usual, through the arpeggiator too. The display shows the split key, for example
`SPLIT C3`. Press LOW SPLIT again to switch it off. The split is saved with the DAW project.

## PATCH

![PATCH](img/patch.jpg)

| Control | What it does |
|---|---|
| **SELECT** (the large encoder) | Steps through the patches: drag it up or down, or use the mouse wheel on it. |
| **Display** | The patch's number, category and name. It also shows messages, for example `SAVED: <name>`, and the LOW SPLIT key. When an oscillator's page is open it shows the wave; otherwise the output. |
| **◀ ▶** | The previous or the next patch. |
| **BROWSE** | A list of all patches by category; your own patches under *User*. At the end: *Reload user patches* and *Open patch folder*. |
| **SAVE** | Saves the sound as a patch of your own. See [Patches](patches.md#save-a-patch). |
| **INIT** | A menu: *Init the patch* (a plain starting sound), or *Init &lt;module&gt;* for the module open in the display. |
| **RANDOM** | Each press makes a new random sound: waves, Mutants, filters, envelopes, LFOs and four mod-matrix slots, in musical ranges and at the level of the factory sounds. With **Shift**, on a module's page: only that module is randomized. |

## CONTROL

![CONTROL on the HOME page](img/control.jpg)

The large display shows one **page** of the module you opened, with eight **fields** side by side. Under each field
are its button and its knob (1–8):

- the knob turns the field's value; the bar at the bottom of the field shows where it stands;
- the button does what its field's button does: open a sub-page (`Edit...`), switch something on or off, or tap a
  tempo;
- a click on a field opens its list of values.

A button is lit when its field is in use; an empty field has a dark button.

The display's top line shows the module's name and, when it has more than one page, the page (for example `PAGE 1/2`). On HOME it shows how many voices play and the tempo.

The buttons on the right side:

| Button | What it does |
|---|---|
| **HOME** | Shows the macros in the display (the HOME page). |
| **EXIT** | One step back: from a sub-page to the module's first page, from there to HOME. |
| **VOICE** | Opens the VOICE module (four pages): Poly, Mono and Unison modes, stereo width, Warm Mode; pitch bend range, vibrato, glide; key and scale, sustain pedal, Snap; VoiceMod. |
| **▲ ▼** (PAGE) | The previous or the next page of the module. |
| **MACRO ASSIGN** | The macros' settings. See below. |
| **MOD MATRIX** | The 32 modulation slots. See below. |
| **PHONE** | Plays and edits DURST from a phone in the same network (REMOTE). |

A module's button in MODULES opens its first page; pressing it again goes to its next page.

**HOME** shows the eight macros. Turn a macro with its knob; its button switches the macro's button value on or off. The MACROS section below has them too.

**MACRO ASSIGN** first lists the eight macros. Press a macro's button (`Edit...`) to open its four pages:

1. Destinations 1–4 (top row) and their depth (bottom row).
2. Destinations 5–8 and their depth.
3. The value each destination takes when the macro's button is on (BtnVal 1–8).
4. The macro's name, its knob value and its button.

**MOD MATRIX** has 32 slots, four per page (eight pages). Each slot has a **source** (for example an LFO, an
envelope, velocity, the mod wheel) and a **destination** (almost any setting), and a **depth** (the bottom row). The
field shows the source and the destination. Press the field's button to switch its knob between the source and the destination (the button lights while it turns the destination).

## MODULES

![MODULES](img/modules.jpg)

One button per module, in groups. Press a button to open that module's pages in CONTROL; the button lights while its
module is open.

| Group | Modules |
|---|---|
| Sources | OSC 1, OSC 2, OSC 3, RING-NOISE; MUTANT 1 and 2 (after OSC 1), MUTANT 3 and 4 (after OSC 2) |
| Mix - filters - amp | MIXER, FILTER 1, FILTER 2, AMP |
| Envelopes | ENV 1–5 |
| LFOs | LFO 1–5 |
| Effects | PRE-FX, DELAY, REVERB, POST-FX |

## FILTER

![FILTER](img/filter.jpg)

Five knobs for the filter chosen with **FILTER 1** or **FILTER 2**. The line above them shows that filter, its type,
cutoff and resonance.

| Knob | Filter 1 | Filter 2 |
|---|---|---|
| **CUTOFF** | Cutoff | Cutoff |
| **RESONANCE** | Resonance | Resonance |
| **DRIVE / MORPH** | Drive | Morph (LP-BP-HP or LP-Notch-HP) |
| **ENV 1** | How much ENV 1 moves the cutoff | the same for Filter 2 |
| **LFO 1** | How much LFO 1 moves the cutoff | the same for Filter 2 |

ENV 1 and LFO 1 are bipolar: the middle is 0, left is negative, right is positive. The filter's type and its other
settings are on the FILTER 1 and FILTER 2 pages (MODULES).

## ARP

![ARP](img/arp.jpg)

| Control | What it does |
|---|---|
| **TEMPO** | The arpeggiator's tempo, when HOST SYNC is off. |
| **RATCHET** | Repeats each step 1, 2, 4 or 8 times. |
| **CHANCE** | How likely a step is to ratchet (with RATCHET above 1). Starts at 100 %: every step ratchets; turn it down for random rolls. |
| **GATE** | How long each note is held. |
| **MODE** | Up, Down, Up/Dn, Up & Dn, Order, Random, Chord or Phrase (64 phrases). |
| **OCTAVE** | How many octaves the arpeggio covers (1–6). |
| **DIVISION** | The length of a step, from 1/1 to 1/64, straight or triplet (T). |
| **SWING** | 50 % is straight; above that, every first step of a pair gets longer and the second shorter (up to 75 %). |
| **ON** | Switches the arpeggiator on or off. |
| **EDIT** | Opens the arpeggiator's two pages in CONTROL: also the octave mode, the length, the phrase (1–64), the step offset and Clock Lock (with HOST SYNC on and the DAW playing, an arpeggio starts on the DAW's beat grid, not at the moment you press the key). |
| **LATCH** | The arpeggio keeps playing after you let go of the keys. |
| **TRIPLET** | Switches DIVISION between straight and triplet values. |
| **TAP TEMPO** | Tap it three or four times in time: TEMPO follows (30–300 BPM). It blinks on the beat. |

The STEP lights below show the step that plays.

## MACROS

![MACROS](img/macros.jpg)

The eight macros, each with its name, its knob and its button. A macro moves up to eight settings at once; the
factory patches use them for the sound's main moves (for example Bloom or Shimmer). The button switches the macro's
button value on or off. What a macro moves is set with **MACRO ASSIGN** in CONTROL (see above).
