# InfeKt for MPC Sample 0.2.1 · Public beta

Play 256 InfeKt patches on the MPC Sample with Melodee. Star a sound with the middle knob, browse your favorites with the right knob, or save a variation in one of 128 user slots. Use the 17 EDIT pages to shape the synth and its effects.

## Install or update

1. Download **InfeKt-Sample-0.2.1.zip** and quit Melodee. Back up your projects and the InfeKt Library folder if you have one.
2. Extract the ZIP. Copy just **CartRack - VST - InfeKt** into **Melodee/Plugins/** on the SD card. Replace any older copy of that plugin folder.
3. Add a Plugin track and choose InfeKt. Enable plug-in screens in Settings > Screen. Press B1 to cycle PANEL, PRESETS and EDIT.
4. Try A028 PowerPadMS. Turn K2 right to star it. Edit the sound, return to PANEL and tap the wheel for Save As New.

## Changes since 0.2.0

- A change to the sound during save or revert confirmation cancels that operation. Reopen the menu and try again.
- Each write uses a fresh temporary file. An interrupted save can no longer have its temporary file reused.
- The plugin exchanges parameter notifications atomically between the interface and audio threads.
- Builds check both factory banks against the original data. Added tests for conflicting saves.

## Scope

Melodee on MPC Sample is the target. Stock firmware and MPC One are unsupported. DFOS is unverified. Melodee's separate PRESETS view remains available for factory sounds. Stars and user banks live in PANEL. Changes to an unsaved patch are lost on program changes. See the README for project compatibility and backup instructions.

For a bug report, include your Melodee version, bank and patch, voice count, and the shortest sequence that reproduces the problem.

Thanks to J0KERPACK, efthymik, the factory sound designers Manuel Schleis, Alan Marcero and Sete, and the Melodee and Open MPC developers. License information and corresponding source accompany the build.
