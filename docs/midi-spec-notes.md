# Kemper MIDI Spec 14.2: Digest for kemper-player-display

This is a working digest of *KEMPER PROFILER MIDI Parameter Documentation 14.2* (rev. June
2026; covers OS 12+). It records what this project needs: addresses, byte layouts and value
tables. The original PDF is kept locally in `docs/` but is gitignored. Page numbers below
refer to it.

> The Profiler Player supports a **subset** of these controllers, depending on its upgrade
> level. Anything marked *Player?* hasn't been confirmed on Player hardware.

---

## 1. Transport basics

- **Instance** in SysEx is always `0x00`. This is not the MIDI channel (p.14).
- The global MIDI channel defaults to **OMNI**. NRPN/CC are received on the global
  channel.
- All values are 7-bit data bytes. 14-bit numbers are split into MSB (upper 7 bits) and
  LSB (lower 7 bits):
  `value = (msb << 7) | lsb`, `msb = (v >> 7) & 0x7F`, `lsb = v & 0x7F`.
- Switch parameters: `0` = off, `1` = on (14-bit: MSB `0x00`, LSB `0x01`). Out-of-range
  values clamp to the highest value, but don't rely on that.
- Continuous parameters span 0–16383. The Profiler smooths them, so 14-bit precision only
  matters for exact target values.

## 2. SysEx framing (p.32–33)

```
F0  00 20 33  00  7F  <function> <payload...>  F7
    |-------| |   |
    mfr ID    |   device ID (7F = omni)
              product type (00 = Profiler; the spec's examples actually send 02,
                            see the note below)
```

> **Product type byte:** the layout table says `$00 = KEMPER PROFILER`, but every worked
> example in the spec uses `02` (e.g. `F0 00 20 33 02 7F 41 00 34 00 F7`). Use **`02`**,
> as the examples do, and confirm on hardware.

### Function codes

| Code | Direction | Meaning |
|---|---|---|
| `01` | ⇄ | Single parameter change (also the reply to `41`) |
| `02` | ⇄ | Multi parameter change (also the reply to `42`) |
| `03` | ⇄ | String parameter (also the reply to `43`) |
| `04` | → | BLOB parameter |
| `06` | → | Extended parameter change (5-byte address/value) |
| `07` | ⇄ | Extended string parameter change |
| `08` | → | Morphed multi parameter change |
| `41` | → | **Request single parameter** |
| `42` | → | **Request multi parameter** (a whole parameter unit) |
| `43` | → | **Request string parameter** |
| `47` | → | Request extended string parameter |
| `7C` | → | Request a value rendered as a string (reply uses function `3C`; CPU-heavy) |
| `05`, `7E`, `7F` | | *reserved* (undocumented) |

## 3. Message layouts

All payloads below follow `F0 00 20 33 02 7F`, and every message ends with `F7`.

| Message | Payload |
|---|---|
| Single param change / reply | `01 00 <page> <addr> <valMSB> <valLSB> [<morphMSB> <morphLSB>]` |
| Multi param change / reply | `02 00 <page> <firstAddr> (<valMSB> <valLSB>)×N` (N ≤ 128, contiguous) |
| String change / reply | `03 00 <page> <addr> <ascii...> 00` |
| Request single | `41 00 <page> <addr>` |
| Request multi | `42 00 <page> <firstAddrOfUnit>` |
| Request string | `43 00 <page> <addr>` |
| Render string | `7C 00 <page> <addr> <valMSB> <valLSB>` → reply `3C 00 <page> <addr> <valMSB> <valLSB> <ascii...> 00` |

Notes:
- A request for a **parameter that doesn't exist is silently ignored.** Use timeouts and
  never block waiting for a reply.
- A **multi request must name the first address of a "parameter unit"** (marked "start of
  parameter unit" in the parameter list). Otherwise it is ignored. The reply covers the
  whole unit, up to 128 values.
- Multi change: values in the middle of the range can't be skipped. Undocumented internal
  params should be sent as 0, except param 2 of effect modules, which should be sent as 1.
- The extended (`06`/`07`/`47`) 5-byte encoding is a 32-bit big-endian value packed into 5
  bytes with 7 bits each (top byte carries 4 bits). See p.39.

### Worked examples (from spec)

```
Request type of module C:        F0 00 20 33 02 7F 41 00 34 00 F7
Request all of module MOD:       F0 00 20 33 02 7F 42 00 3A 00 F7
Request current Rig Name:        F0 00 20 33 02 7F 43 00 00 01 F7
Set module A Mix to 50%:         F0 00 20 33 02 7F 01 00 32 04 40 00 F7
Render DLY Ducking @8192:        F0 00 20 33 02 7F 7C 00 3C 35 40 00 F7
  reply "<0.0>":                 F0 00 20 33 02 7F 3C 00 3C 35 40 00 3C 30 2E 30 3E 00 F7
```

## 4. NRPN (p.12–13)

CC99 = page (MSB), CC98 = address (LSB), CC6 = value MSB, CC38 = value LSB. The value is
applied when CC38 arrives, and the address is remembered between messages. CC119 sends a
7-bit value instead of CC6+CC38 (scaled internally, 127→16383).

## 5. Plain MIDI CCs (p.8–11)

### Continuous

| CC | Function |
|---|---|
| 1 | Wah pedal |
| 4 | Pitch pedal |
| 7 | Volume pedal |
| 10 | Panorama |
| 11 | Morph pedal |
| 68 / 69 | Delay Mix / Feedback |
| 70 / 71 | Reverb Mix / Time |
| 72 | Gain |
| 73 | Monitor output volume |

### Switches (1 = on, 0 = off)

| CC | Function |
|---|---|
| 16 | toggle all modules A–REV (any value) |
| 17 | module A |
| 18 | module B |
| 19 | module C |
| 20 | module D |
| 22 | module X |
| 24 | module MOD |
| 26 | module DLY (off **without** spillover) |
| 27 | module DLY (off **with** spillover) |
| 28 | module REV (off **without** spillover) |
| 29 | module REV (off **with** spillover) |
| 30 | Tap tempo (any value); hold 1 for 3 s → Beat Scanner |
| 31 | **Tuner mode** 1 open / 0 close |
| 33 | Rotary speed fast/slow |
| 34 | Delay Infinity (all modules) |
| 35 | Delay+Reverb Freeze (all modules) |
| 47 | Preselect Performance index 0–124 (Perf mode; loads on next CC50–54) *Player ✓* |
| 48 / 49 | Performance up / down (Browser: next/prev rig, see p.10) *Player ✓* |
| 50–54 | Load Slot 1–5 (value 1, then 0 to close the transaction); repeated presses trigger morph *Player ✓* |
| 75–78 | Effect buttons I–IIII |
| 80 | Morph button (1 = ramp to morph, 0 = ramp to base) |
| 81 / 82 | Looper start / stop (1 on press, 0 on release) |

## 6. Parameter pages (NRPN page = SysEx "controller MSB")

### Page 4 (`0x04`): Rig settings

| Addr | Param | Notes |
|---|---|---|
| 0 | Tempo bpm | unit start |
| 1 | Rig Volume | unit start |
| 2 | Tempo Enable | unit start |
| 3 | Panorama | unit start (with 4) |
| 4 | Transpose Pitch | range 28–100 |
| 64 | Stomps Section On/Off | unit start |
| 65 | Stack Section On/Off | unit start |
| 66 | Effects Section On/Off | unit start |
| 68 | Volume Pedal Location | 0–4; unit start (with 69) |
| 69 | Volume Pedal Range | |
| 71 | Parallel Path Enable | unit start (71–74) |
| 72 | Parallel Path Mix | |
| 73 | Rig Spillover Off | |
| 74 | DLY+REV Routing | |

### Page 5 (`0x05`): Fixed FX (the Player's built-in blocks)

| Addr | Param | Unit start |
|---|---|---|
| 1 | Fixed Transpose On/Off (pitch amount is page 4 / 4) | 0 |
| 6 | Fixed Noise Gate On/Off | 5 |
| 7 / 8 | Noise Gate Threshold / Decay | |
| 11 | Fixed Compressor On/Off | 10 |
| 12 | Compressor Threshold | |
| 16 | Fixed Pure Booster On/Off | 15 |
| 17 | Pure Booster Volume | |
| 21 | Fixed Wah Wah On/Off | 20 |
| 22 | Wah Pedal Mode (2–5) | |
| 26 | Fixed Vintage Chorus On/Off | 25 |
| 27 / 28 / 29 | Vintage Chorus Range / Depth / Mix | |
| 36 | Fixed Air Chorus On/Off | 35 |
| 37 / 39 | Air Chorus Depth / Mix | |
| 41 | Fixed Double Tracker On/Off | 40 |
| 42 / 44 | Double Tracker Looseness / Stereo | |

To read all of one fixed block in a single round trip, request its unit start, e.g.
`42 00 05 05` → the noise gate unit.

### Page 9 (`0x09`): Input

0 = unit start, 3 = Noise Gate Intensity, 4 = Clean Sense, 5 = Distortion Sense.

### Page 10 (`0x0A`): Amplifier

0 = Amp Model (1 Kemper Generic, 2–25 specific models; unit start), **2 = On/Off**,
3 = Volume, 4 = Generic Gain, 5 = Clean Compensation, 6 = Definition, 7 = Clarity,
8 = Power Sagging, 9 = Pick, 10 = Compressor, 11 = Tube Shape, 12 = Tube Bias,
13 = Gain Pot Reference, 14 = Amp Model Gain, 15 = Direct Mix, 21 = BrightCap Intensity.

### Page 11 (`0x0B`): Amp EQ

0 = unit start, 4 = Bass, 5 = Middle, 6 = Treble, 7 = Presence, 8 = Position Pre/Post.

### Page 12 (`0x0C`): Cabinet

0 = unit start, **2 = On/Off**, 4 = High Shift, 5 = Low Shift, 6 = Character,
7 = Pure Cabinet, 8 = Kone Imprint (0–18, 126 Full-Range, 127 Global), 9 = Low Cut,
10 = High Cut, 11 = Resonance Freq, 12 = Resonance Intensity.

### Effect modules: pages 50–61

| Module | Page dec | Page hex | On/off CC | Freeze (page 125) |
|---|---|---|---|---|
| A | 50 | `0x32` | 17 | 107 |
| B | 51 | `0x33` | 18 | 108 |
| C | 52 | `0x34` | 19 | 109 |
| D | 53 | `0x35` | 20 | 110 |
| X | 56 | `0x38` | 22 | 111 |
| MOD | 58 | `0x3A` | 24 | 113 |
| DLY | 60 | `0x3C` | 26/27 | 114 |
| REV | 61 | `0x3D` | 28/29 | 115 |

All modules share the same address layout. The ones this project needs:

| Addr | Param |
|---|---|
| **0** | **Type** (Appendix B below; unit start) |
| **3** | **On/Off** |
| 4 | Mix |
| 6 | Volume |
| 7 | Stereo |
| 8–109 | type-specific (wah, drive, mod, EQ, pitch, delay, reverb parameters; see PDF p.22–26) |

A single `42 00 <modPage> 00` returns the type, the on/off state and every other parameter
of a slot in one reply. This is the cheapest way to refresh a slot.

### Page 125 (`0x7D`): Looper and Freeze

88 = Rec/Play/Overdub (unit start), 89 = Stop, 90 = Trigger, 91 = Reverse,
92 = Half Speed, 93 = Cancel/Reactivate Overdub, 94 = Erase (send 1 on press, 0 on
release). 107–115 = per-module Freeze (see the table above).

### Page 127 (`0x7F`): System / global

0 = Main Out Vol, 1 = Headphone Vol, 2 = Monitor Vol, 3 = Direct Out/Send 1 Vol,
4 = S/PDIF Vol, 8 = Monitor Cab Off, 12–15 = Main EQ B/M/T/P, 16 = Output Low Cut,
17–20 = Monitor EQ B/M/T/P, 21 = Output High Cut, 32–34 = Aux In → Main/Monitor/Headphones,
36 = Space Intensity, 37 = Space Routing, 38–42 = Kone Mode/Bass Boost/Imprint/Directivity/Sweetening,
44 = Input Source, 50 = Pure Cabinet Enable, 51 = Pure Cabinet Level, 52 = Looper Volume,
53 = Looper Location, 59 = Aux → Mono.
(The "unit start" annotations on PDF p.30 are misaligned in the layout. Check them before
using multi requests on page 127.)

### Page 118 (`0x76`): User scales

0–11 = Scale 1 steps 0–11, 12–23 = Scale 2 steps 0–11 (values 26–99).

## 7. String parameters: page 0 (Appendix C)

| Addr | String | Addr | String |
|---|---|---|---|
| **1** | **Rig Name** | 21 | Year of Production |
| 2 | Rig Author | 32 | Cabinet Name |
| 3 | Rig Creation Date | 33 | Cabinet Author |
| 4 | Rig Comment | 36 | Cabinet Location |
| 10 | **Amp Name** | 37 | Cabinet Manufacturer |
| 11 | Amp Author | 38 | Microphone Model |
| 14 | Amp Location | 39 | Cabinet Comment |
| 15 | Amp Manufacturer | 40 | Microphone Position |
| 16 | Amp Comment | 41 | Speaker Configuration |
| 18 | Amp Model | 42 | Cabinet Model |
| 19 | Amp Channel | 44 | Speaker Manufacturer |
| 20 | Pickup Type | 45 | Speaker Model |

Valid characters (Appendix A): `A–Z a–z 0–9 space ! $ & ' ( ) * + - . / \ = : ; _ # ?`.
Names never contain a double space.

## 8. Effect type values (Appendix B)

These are 14-bit combined values from address 0 of a module. The "Short" column is a
suggested 3–4 character label for the 40×30 px slot buttons. It's our own choice, not from
the spec.

| Val | Type | Short | Val | Type | Short |
|---|---|---|---|---|---|
| 0 | empty | — | 81 | Phaser | Phs |
| 1 | Wah Wah | Wah | 82 | Phaser Vibe | Vibe |
| 2 | Wah Low Pass | WLP | 83 | Phaser Oneway | Ph1 |
| 3 | Wah High Pass | WHP | 89 | Flanger | Flg |
| 4 | Wah Vowel Filter | Vowl | 91 | Flanger Oneway | Fl1 |
| 6 | Wah Phaser | WPh | 97 | Graphic Equalizer | GEQ |
| 7 | Wah Flanger | WFl | 98 | Studio Equalizer | SEQ |
| 8 | Wah Rate Reducer | WRR | 99 | Metal Equalizer | MEQ |
| 9 | Wah Ring Modulator | Ring | 100 | Acoustic Simulator | Acou |
| 10 | Wah Freq Shifter | WFS | 101 | Stereo Widener | Wide |
| 11 | Pedal Pitch | PPit | 102 | Phase Widener | PWid |
| 12 | Wah Formant Shifter | Fmnt | 103 | Delay Widener | DWid |
| 13 | Pedal Vinyl Stop | Vnyl | 104 | Double Tracker | Dbl |
| 17 | Bit Shaper | Bit | 113 | Treble Booster | TBst |
| 18 | Octa Shaper | Octa | 114 | Lead Booster | LBst |
| 19 | Soft Shaper | Soft | 115 | Pure Booster | Bst |
| 20 | Hard Shaper | Hard | 116 | Wah Pedal Booster | WBst |
| 21 | Wave Shaper | Wave | 121 | Loop Mono | Loop |
| 32 | Kemper Drive | KDrv | 122 | Loop Stereo | LpSt |
| 33 | Green Scream | Grn | 123 | Loop Distortion | LpD |
| 34 | Plus DS | +DS | 129 | Transpose | Trsp |
| 35 | One DS | 1DS | 130 | Chromatic Pitch | Chrm |
| 36 | Muffin | Muff | 131 | Harmonic Pitch | Harm |
| 37 | Mouse | Mous | 132 | Analog Octaver | Oct |
| 38 | Kemper Fuzz | Fuzz | 137 | Dual Chromatic | DChr |
| 39 | Metal DS | MDS | 138 | Dual Harmonic | DHrm |
| 42 | Full OC | FOC | 139 | Dual Crystal | DCry |
| 49 | Compressor | Comp | 140 | Dual Loop Pitch | DLpP |
| 50 | Auto Swell | Swel | 145 | Legacy Delay | LDly |
| 51 | Compressor Sidechain | CmSC | 146 | Single Delay | Dly |
| 57 | Noise Gate 2:1 | Gt2 | 147 | Dual Delay | DDly |
| 58 | Noise Gate 4:1 | Gt4 | 148 | Two Tap Delay | 2Tap |
| 64 | Space | Spce | 149 | Serial TwoTap Delay | S2T |
| 65 | Vintage Chorus | VCh | 150 | Crystal Delay | CDly |
| 66 | Hyper Chorus | HCh | 151 | Loop Pitch Delay | LPD |
| 67 | Air Chorus | ACh | 152 | Freq Shifter Delay | FSD |
| 68 | Vibrato | Vib | 161 | Rhythm Delay | RDly |
| 69 | Rotary Speaker | Rot | 162 | Melody Chromatic | MChr |
| 70 | Tube Bias Tremolo | Trem | 163 | Melody Harmonic | MHrm |
| 71 | Micro Pitch | uPit | 164 | Quad Delay | QDly |
| 75 | Photocell Tremolo | PTrm | 165 | Quad Chromatic | QChr |
| 76 | Harmonic Tremolo | HTrm | 166 | Quad Harmonic | QHrm |
| 77 | Pulse Sliver | Slcr | 177 | Legacy Reverb | LRev |
| 78 | Saw Slicer | SSlc | 178 | Natural Reverb | NRev |
| 79 | Pulse Autopanner | Pan | 179 | Easy Reverb | ERev |
| 80 | Saw Autopanner | SPan | 180 | Echo Reverb | EcRv |
| | | | 181 | Cirrus Reverb | Cirr |
| | | | 182 | Formant Reverb | FRev |
| | | | 183 | Ionosphere Reverb | Iono |
| | | | 193 | Spring Reverb | Sprg |

An effect's color category can be derived from these value ranges: 1–13 wah/filter,
17–42 distortion, 49–58 dynamics, 64–91 modulation, 97–104 EQ/stereo, 113–116 boost,
121–123 loop, 129–140 pitch, 145–166 delay, 177–193 reverb.

## 9. Suggested refresh sequence on rig change

This is a design sketch built on the spec above, not something from the spec:

1. `43 00 00 01` → Rig Name → `ui_Rig_Name_Label`
2. For each fixed block, `41 00 05 <onOffAddr>` (1, 6, 11, 16, 21, 26, 36, 41)
3. `41 00 0A 02` (Amp on/off), `41 00 0C 02` (Cab on/off)
4. For each module page (32 33 34 35 38 3A 3C 3D): `41 00 <page> 00` (type) and
   `41 00 <page> 03` (on/off). Alternatively, use one `42 00 <page> 00` per module
   (bigger replies, fewer round trips).

That's about 27 small requests. Pipeline them, match replies by `(page, addr)` rather than
by order, and use a timeout per request, because requests for unsupported parameters get
no reply. The spec defines no rig-change notification, so the trigger has to be one of:
the Player echoing PC/CC, polling the rig name, or the undocumented `7E` mode. See the
open questions in `AGENTS.md`.

---

## 10. Observed on a real Player (2026-12-03, USB, read-only probe)

These were tested with SysEx requests from a PC. Nothing was written to the Player.

- **USB:** these probes used the Player's **USB-B** (device) port, where it shows up as a
  class-compliant MIDI device named "Profiler". The display will connect to the
  **USB-A** (host) port instead, as a USB MIDI device. The results below are assumed to
  carry over to that port; this is not yet tested.
- **Product byte:** requests with `02` and `00` both work.
- **Reply header is `00 20 33 00 00`:** product `00` and device ID `00`, whatever the
  request used. Parsers must match only the manufacturer ID (`00 20 33`) and not expect
  `02 7F` back.
- **These answered:**
  - rig name (0/1) and rig author (0/2);
  - fixed FX on/off at page 5, addresses 1, 6, 11, 16, 21, 26, 36, 41;
  - amp on/off (10/2) and cab on/off (12/2);
  - section on/off (4/64–66);
  - type (addr 0) and on/off (addr 3) for **all 8 modules**: A–D, X, MOD, DLY, REV.
- **No reply:** Amp Name string (0/10). Not needed; the display shows amp on/off only.
- **Multi requests work:** `42 00 3C 00` returns the whole DLY unit, with type at index 0
  and on/off at index 3. Fixed-FX units also work, e.g. `42 00 05 05` → gate values 5–8.
- Example values seen:
  - DLY type `01 13` = 147 (Dual Delay);
  - REV type `01 33` = 179 (Easy Reverb);
  - empty modules = 0.
- **No unsolicited output.** Over USB-B, the Player sent nothing on its own during rig
  switches or opening/closing the tuner. Rig changes have to be found by polling.
- **Polling works.** With a ~0.4 s cycle (rig name + 8 fixed FX + amp/cab + 8 module multi
  requests), every rig switch was caught.
- **Reads during a rig load are inconsistent.** On-off and type values sometimes changed
  one poll *before* the rig name did, and the same rig gave different values on different
  visits. Wait about 500 ms after a detected change and re-read before drawing.
- **Tuner:** neither tuner state nor pitch can be read. There is no unsolicited output and
  no documented parameter for it. CC 31 can only open or close the tuner.
