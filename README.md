# CartRack InfeKt for MPC Sample

**256 factory patches · 128 user slots · 1–16 voices · Melodee**

A port of the [InfeKt-FM1](https://github.com/j0kerpack/InfeKt-FM1) synth for the Akai MPC Sample. Browse sounds with three knobs, save your own variations and keep a favorites list across projects. The instrument runs locally in stereo at 44.1 kHz.

![PANEL with a starred factory patch](docs/home.png) ![Library menu with Save As New selected](docs/menu.png)

[Release and installation notes](RELEASE.md) · [All controls and factory sounds](Controls.md) · [Credits and licenses](THIRD_PARTY_NOTICES.md)

Download **InfeKt-Sample-0.2.1.zip** from Releases for the plugin. This is a Linux ARM64 VST2 for **MPC Sample running Melodee**. Version 0.2.0 was played on hardware. Version 0.2.1 includes additional save protections. DFOS is unverified. Stock Sample firmware and the original MPC One are unsupported.

## Install

Quit the host and extract the ZIP on your computer. Copy only the entire **CartRack - VST - InfeKt** folder to **Melodee/Plugins/** on your card. Keep FMini installed. The two synths have different names and IDs. For DFOS try **VST2 Plugins/** at the card root and expect its native controls.

Start a fresh project at low monitor volume. Add a Plugin track, load InfeKt, select A001 j0kr waves and hold a chord. Let it ring for a few seconds. On Melodee use PRESETS and the encoder, or turn K1 on PATCH. Try A028 PowerPadMS, B067 Dreamer and B075 SpaceWreck. Compare the SHIMMER amount at zero and the stored value on A001. Shimmer needs a reverb mode and a nonzero send. A001 is the only factory sound with a custom shimmer extension. The other programs use default shimmer settings. Different patches use different effects. Delay and reverb share a mode selector.

Start at eight voices. If you hear crackle try four on PATCH. Unison consumes multiple voices per played note. Check CPU and audio dropouts in Melodee's system view. Before using a busy project, save a test with two tracks on different patches, reboot and check edits on both. If the custom art does not appear check Settings > Screen > Plug-in screens. To remove the plugin quit the host and remove its folder.

## Library controls on Melodee

With Melodee closed, replace the old **CartRack - VST - InfeKt** folder. Keep only one copy in Plugins. No firmware changes. Enable plug-in screens in Settings > Screen. B1 cycles PANEL, PRESETS and EDIT. The new library is on PANEL. The familiar 17 pages remain on EDIT. PRESETS continues to list factory programs.

| Control on PANEL | Action |
|---|---|
| K1 | Browse within the current bank. Returns the wheel to all patches. |
| K2 | Turn right into the upper third to star or left into the lower third to unstar. |
| K3 | Browse stars across all three banks. The wheel now steps through favorites only. |
| Wheel | Move one patch at a time. Release notes before switching. |
| Minus / Plus | Switch banks and leave favorites browsing. Empty slots are skipped. |
| Shift + turn | Open the library menu. Release Shift before pressing. A plain wheel tap also opens it. |
| Turn and tap | Choose an item. Confirmation starts on Cancel. Turn right and tap to approve. |

1. Tweak a factory sound in EDIT, then use B1 to return to PANEL. Open **Save As New**. The suggested slot is the first free one in U001 through U128.
2. Tap to accept the suggested name. To edit it, turn to select a character and tap to advance. Minus and Plus move the cursor. Shift + turn jumps to Done. Release Shift, tap Done, turn right and tap Save. Names are up to 12 characters.
3. Wait for **Saved Uxxx** before changing tracks or powering down. Star your new patch with K2. Try it from another project after restarting.
4. **Overwrite** replaces the selected U sound with the current edits. **Rename** changes only the saved name. **Revert** discards edits and reloads the selected sound. **Delete** removes a U file and its star. A and B cannot be overwritten or deleted.

Changing sounds discards unsaved edits. Stars bookmark slots and do not save edits. K1 and K3 are absolute controls. For precise steps use the wheel. The knob gestures belong only to PANEL. Shift + press is reserved by the host. Use normal Melodee controls for the bank buttons. Stock controls may map them to wheel turns.

Back up **Melodee/InfeKt Library/** on your SD card. Each U slot is a separate U001.patch through U128.patch file. Numbered .star markers track favorites. Copy files with Melodee closed and avoid replacing occupied slots. Malformed files are reserved. A write error or a conflicting edit detected before writing cancels that save. If a patch changes while confirming Save or Revert, try again after the edits stop. The plugin needs write access alongside Plugins. Keep the documented install depth.

Project state still embeds the sound independently of the card. A slot number identifies its library entry and may refer to a different sound if the slot has since been reused. A project using a user slot needs 0.2.0 or newer. Save a separate test project first. The 0.1.0 browser demo and hosts without the Sample screen API do not have this menu.

## Playing

There are two banks of 128. The browser demo runs offline. Open InfeKt-0.1.0.html in a desktop browser. Select a patch, use HOLD or A S D F G H J K. Hold Shift for softer notes. M sends the wheel, P the pedal and Z/X bend after audio starts. Escape releases notes. A / B jumps between corresponding slots. Brackets change pages. Browser JSON files are local to the demo. The hardware saves changes with projects. The desktop preview uses the main thread and can stutter under load.

The 17 pages expose a subset of the full patch. The original engine uses the remaining settings, including the modulation matrix. No external bank import or split/layer editor in this build. Switch patches with notes released. Parameter readouts generally show raw engine units. Linked filters and synced delays can change how values are interpreted. MIDI CC follows InfeKt page-A numbers for exposed parameters (40 cutoff 1, 42 resonance 1), plus CC 1, 64, 120 and 123. CC 74 is not the cutoff here. Host tempo follows valid VST position and tempo data, otherwise the patch clock is used. Output and voice limit persist when switching programs in an instance. Output 100 gives unity gain below the soft ceiling. Peaks above 0.85 are softened to protect the 16-bit output.

## Build and verification

Run bash build.sh from the source root on macOS with Clang, Zig 0.13.0, Python 3.12 with Pillow 13 and Node installed. Set ZIG to the Zig executable if necessary. The build refreshes generated parameter files in the source tree. Binaries and tests go to build/. Run the following from a clean checkout.

```sh
bash build.sh
python3 pack.py
```

Run `bash tools/sanitize.sh` after the build for native AddressSanitizer and UndefinedBehaviorSanitizer checks.  Optional DOM checks use jsdom 24 and node smoke.cjs. Run node listen.cjs for four original seven-second chord excerpts from A001, A028, B067 and B075 with peak matching and end fades. No external FX.

The library harness drives VST2 screen callbacks with simulated pots, Shift and encoder events in a temporary directory. Native Mac tests cover the wrapper, program names, per-instance recall, all factory patches and shimmer routing. The browser test compares 192 blocks of A001 against the native reference and renders the bank. The SDK checks page definitions. These tests do not measure Sample CPU or confirm the device UI.

## Credits

This is an independent adaptation of efthymik's InfeKt-FM1-plugin at 5c80d5e81cb6f1bf1aff2b8b1be543f0eca7c931 (https://github.com/efthymik/InfeKt-FM1-plugin) using J0KERPACK's InfeKt-FM1 1.26.0 (https://github.com/j0kerpack/InfeKt-FM1). See UPSTREAM.md and THIRD_PARTY_NOTICES.md. This port uses the C engine, patch parser and factory data, with a new VST2 adapter, WebAssembly demo, 16-voice build, output protection and Sample controls. The desktop JUCE and VST3 SDK components are not included.

Port under AGPL-3.0-only, engine under GPL-3.0-only with the additional permission included. Factory banks by Manuel Schleis, Alan Marcero and Sete remain separate works. See factory/CREDITS.txt. Open MPC wrapper and tools by sd88me (MIT, d4340b735928a45df1495158c3c875bf51b01114). Sample Plugin SDK parser by Kerem Kilic, Ellic Studio (MIT, aba372e51204c6dc72d1cca164572175d971e9e9). Inter Tight under OFL. Retain the corresponding source, licenses and bank notices with releases.
