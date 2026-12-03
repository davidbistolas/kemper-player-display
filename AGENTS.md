# AGENTS.md

Instructions for AI coding agents (Claude Code, Codex, etc.) working in this repo.
`CLAUDE.md` imports this file; edit this one, not that one.

## What this project is

An open-source status display for the **Kemper Profiler Player** (Level 3 upgrade). A small
ESP32 board with an LCD connects to the Player over MIDI. When the rig changes, it reads the rig
name and the on/off state of every effect block and shows them. See [README.md](README.md).

- **Target hardware:** Waveshare **ESP32-S3**-LCD-1.47 (172×320 ST7789 LCD). The S3 has USB
  OTG, so TinyUSB can run USB MIDI as either device or host. The ESP32-C6-LCD-1.47 the UI
  was first laid out on can't do USB MIDI (its USB port is serial/debug only). It's been set
  aside for a future Bluetooth side project; don't target it for the main build.
- **Target MIDI spec:** Kemper Profiler MIDI Parameter Documentation **14.2**.
- **UI:** LVGL 9.x, designed in SquareLine Studio 1.6.3. The generated code is in `UI/`.
- **Firmware:** not started yet. Expect ESP-IDF + CMake + LVGL.

## Repo layout

| Path | What | Who edits it |
|---|---|---|
| `UI/` | SquareLine-generated LVGL C code (screens, helpers) | **SquareLine only.** It is regenerated on every export. |
| `UI/Squareline/` | SquareLine project (`.spj`, backups, assets) | SquareLine only |
| `components/kemper_fx/` | ESP-IDF component: effect-type table (`kemper_fx.c`, pure C) and slot-button styling (`kemper_fx_ui.c`, LVGL) | Agents and humans |
| `docs/midi-spec-notes.md` | Digest of the Kemper MIDI spec as it applies to this project | Agents and humans |
| `docs/*.pdf` | Kemper's original spec PDF. **Gitignored**: it's Kemper's copyrighted doc, so it isn't redistributed. | Not committed |

## Rules

1. **Don't edit generated files in `UI/`.** SquareLine overwrites them on export. Put
   behaviour in firmware code that includes `ui.h`, or in `UI/ui_events.c` /
   `ui_comp_hook.c`, which SquareLine leaves alone. If a UI change is needed (layout,
   widget names), say so and the human will make it in SquareLine.
2. **Use the spec digest first.** Look up MIDI addresses, SysEx formats and effect-type
   values in [docs/midi-spec-notes.md](docs/midi-spec-notes.md). Go to the PDF only for
   things the digest doesn't cover, and add what you find to the digest.
3. **Never commit the Kemper PDF**, and don't paste large verbatim chunks of it into the
   repo. Facts (addresses, byte layouts, value tables) are fine.
4. **Stick to spec 14.2.** If you rely on anything undocumented (for example function codes
   marked *reserved*), label it as undocumented in code comments and in the digest.
5. **Keep it embedded-friendly:** no dynamic allocation in the MIDI path, fixed-size
   buffers, and no blocking calls on the LVGL task. All LVGL calls go on one task, or
   through `lv_lock()`/`lv_unlock()`.
6. **Commit messages:** imperative mood, short subject. Don't commit or push unless asked.

## UI widget → Kemper parameter map

This is the Player's signal chain in order, confirmed by the project owner. Every address
answered a read on the owner's Player (2026-12-03). All on/off parameters are 0 = off,
1 = on.

There are two kinds of button:
- **Fixed** blocks are always the same effect, so the SquareLine styling stays and only the
  on/off state changes.
- **Configurable slots** hold any effect. They're coloured by effect type with
  `kfx_ui_style_slot(btn, type, on)` from `components/kemper_fx`. One multi-request
  (`42 00 <page> 00`) returns the type at index 0 and on/off at index 3.

| UI widget | Kind | Kemper block | NRPN page / addr |
|---|---|---|---|
| `ui_Rig_Name_Label` | — | Rig Name (string) | string page 0 / 1 |
| `ui_Pitch_Button` "Pit" | fixed | Transpose On/Off | 5 / 1 |
| `ui_Noise_Gate_Button` "Gate" | fixed | Noise Gate On/Off | 5 / 6 |
| `ui_Compressor_Button` "Cmp" | fixed | Compressor On/Off | 5 / 11 |
| `ui_Boost_Button` "Bst" | fixed | Pure Booster On/Off | 5 / 16 |
| `ui_Wah_Button` "Wah" | fixed | Wah Wah On/Off | 5 / 21 |
| `ui_Pre_Amp_Chorus_Button` "Chr" | fixed | Vintage Chorus On/Off | 5 / 26 |
| `ui_Slot_Button_1..4` | slot | Effect modules A, B, C, D | pages 50–53 (`0x32`–`0x35`) |
| `ui_Amp_Button` | fixed | Amplifier On/Off (no amp name needed) | 10 / 2 |
| `ui_Cab_Button` | fixed | Cabinet On/Off | 12 / 2 |
| `ui_Slot_Button_5..6` | slot | Effect modules X, MOD | pages 56, 58 (`0x38`, `0x3A`) |
| `ui_Post_Amp_Chorus_Button` "Chr" | fixed | Air Chorus On/Off | 5 / 36 |
| `ui_Double_Tracker_Button` "Dbl" | fixed | Double Tracker On/Off | 5 / 41 |
| `ui_Slot_Button_7..8` | slot | Effect modules DLY, REV | pages 60, 61 (`0x3C`, `0x3D`) |

### Slot colours (owner's spec)

| Colour | Effects |
|---|---|
| Red | distortion, booster, shaper |
| Orange | wah |
| Yellow | equalizer (graphic, studio, metal) |
| Green | delay, reverb, space |
| Light green | pitch-shifter delay |
| Cyan | compressor, noise gate |
| Blue | chorus (vintage, hyper, air, micro pitch, vibrato) |
| Purple | phaser, flanger (including vibe and oneway) |
| Pink | effect loop |
| White | pitch shifter |

Types this list doesn't cover were assigned a best guess. They're marked `// assumed` in
`kemper_fx.c`.

## Open questions / known issues

- **USB topology.** The Player has two USB ports:
  - **USB-B** is a device port. It shows up on a PC as the MIDI device "Profiler", and all
    probing so far went through it.
  - **USB-A** is a MIDI host port. The display plugs in here as a class-compliant **TinyUSB
    MIDI device**, powered from the Player's VBUS.

  Still unverified: whether SysEx requests and replies over the USB-A host port behave the
  same as over USB-B. Test this first once the S3 enumerates.
- **Rig-change detection: poll (confirmed 2026-12-03).** Over USB-B, the Player sent
  nothing at all on its own during rig switches or tuner use. Polling at ~0.4 s caught
  every rig switch. Two findings for the design:
  - **Reads during a rig load are inconsistent.** Effect states sometimes changed one poll
    *before* the rig name did, and the same rig showed different DLY values on different
    visits. After any detected change, wait about 500 ms, re-read everything, and only then
    update the UI. Also poll the effect states on their own, not only when the rig name
    changes.
  - **Deferred test:** toggling an effect with a footswitch mid-rig (the owner's pedal
    needs reconfiguring first). Expected to show up through the same on/off polls.
- **No tuner (decided 2026-12-03).** The Player exposes no tuner state or pitch data over
  documented MIDI. Polling saw nothing and the Player sends nothing on its own; see the
  digest. The tuner screen is out of scope. `ui_Tuner_Screen` is to be removed in
  SquareLine; don't build firmware for it.
- `.vscode/settings.json` points `cmake.sourceDirectory` at a folder that doesn't exist
  (`WaveShareC6lvglexample-main/NewYearExample`).
