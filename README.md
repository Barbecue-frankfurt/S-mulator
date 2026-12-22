# S-mulator

An emulation of the **Roland S-550** and **Roland S-760** samplers as a plug-in (VST3, Audio Unit) and standalone app for macOS.
The screen is a pixel-exact copy of the original monitor screens, so you operate it the way you would operate the real machine
(manual in hand, pages and menus in the same places). Switch between the two machines in **Options > System**.

*Not a Roland product. Roland, S-550 and S-760 are trademarks of Roland Corporation; this project is not affiliated with or endorsed by Roland.*

## Please read first

This is an **early, experimental version** and it was **written with the help of Claude, an AI by Anthropic**.
It will contain bugs and incomplete features. It may crash your DAW, play wrong sounds, or damage or overwrite data
(for example hard disk or floppy images, and project files), so **always work on copies and keep backups**.
Saving to a hard disk image writes directly into the image file.

**Use it at your own risk.** The software is provided "as is", without warranty of any kind, and the authors are not liable
for any damage or loss. It has not been tested on a wide range of Macs and DAWs. Bug reports and feedback are welcome.

## What it does

**S-760**
- Plays S-760 sound data: performances, patches, partials and samples, 16 parts, TVF / TVA / LFO, loop modes
- Edits on the screen like the original (mouse operation of the S-760 with its monitor)
- Disk Load / Disk Save with floppy images (720 KB and 1.44 MB, sets of several disks), hard disk images and CD-ROM images (ISO),
  by Volume, Performance, Patch, Partial or Sample
- Creates empty S-760 hard disk images (Options > Create HD Image 760)
- Imports Akai CD-ROMs and S-550 / S-330 data (Convert Load), WAV / AIFF files (Load Wave)
- Sampling through the plug-in input, SysEx link to a real S-760

**S-550**
- Plays S-550 sound data: 16 voices, 8 parts (multitimbral), 64 patches, 32 tones, Wave Banks A/B and C/D
- Edits everything on the screen: Patch, Tone, Split, TVF, TVA, LFO, Loop, Wave Draw, Key Map, Function and MIDI pages
- Samples through the plug-in input, imports WAV / AIFF / MP3
- Floppy images (IMG), hard disk images (SCSI), a USB floppy drive, SysEx link to a real S-550

Both: 8 individual stereo outputs, master VOLUME and REC LEVEL in the strip under the screen.

## Install

Open `S-mulator_<date>.dmg`, right-click `S-mulator installieren.pkg` > **Open**, choose VST3 and/or Audio Unit.
macOS asks once for confirmation because the file is not notarized. Then restart your DAW (rescan plug-ins).

Plug-ins are installed to `/Library/Audio/Plug-Ins/VST3` and `/Library/Audio/Plug-Ins/Components`.
To remove them, delete `S-mulator.vst3` and `S-mulator.component` there.

## Use in a DAW

1. Create an instrument track and load **S-mulator**. It starts empty.
2. Send MIDI to it. Each part listens to its own MIDI channel.
3. Load sounds from the **Disk** menu: floppy image, hard disk image or CD image (assign images in **Options > Hard disk images**).

**Mouse:** click a value to change it, the wheel changes values, right click outside a window closes it.
**Keyboard:** type into name fields.

**Sampling input:** switch on the plug-in's *Sidechain* in your DAW and route the track you want to sample to it.

**Individual outputs:** enable *Out 1 ... Out 8* in your DAW's output routing. An output the DAW does not use plays in the main mix.

**Options** (button above the screen): version, hard disk images, create hard disk images, MIDI link, system (S-550 / S-760), display size.

## Build it yourself

Needs the Xcode command line tools and CMake (`xcode-select --install`, `brew install cmake`).

```bash
./build.sh all          # Standalone + VST3 + AU (Release), plug-ins are copied to ~/Library/Audio/Plug-Ins
./build.sh clean all    # the same from scratch
bash Tools/make_dmg.sh  # installer (VST3 + AU, Apple Silicon + Intel) as a .dmg on the Desktop
```

JUCE 8 is downloaded automatically on the first run. CMake targets: `S5Sampler_VST3`, `S5Sampler_AU`, `S5Sampler_Standalone`.

The tests in `Tests` and `Tools/os_vergleich` need sound disk images, which are not included (see below).

## Good to know

- The plug-in keeps its data in the DAW project; the S-760 internal memory is also kept in
  `~/Library/Application Support/S-mulator`. The standalone app starts empty.
- Samples play at their original rate; the plug-in resamples to the project rate.

## Roland material

No Roland samples, sound disks, manuals or system software are included; they must come from your own copies.
The screen fonts and the screen texts / page layouts were read from the Roland system software
(S-550 ROM, S-760 system disk v2.24) so that the screens look like the original
(`Source/Screen/Font*.inc`, `Source/Screen760/FontS760.inc`, `Source/Screen760/OsPages.inc`).
No program code of Roland is included.

## License

Free and non-commercial. The source code is released under the **GNU Affero General Public License v3 (AGPL-3.0)**,
see `LICENSE`. This is required because the plug-in is built with [JUCE](https://juce.com), which is available under AGPLv3.

## Folders

`Source/Screen`, `Source/Engine`, `Source/Data`, `Source/Midi` S-550 (screen and pages, sound engine, data formats, SysEx) ·
`Source/Screen760`, `Source/Engine760`, `Source/Midi760` S-760 · `Source/Platform` files, disk images, USB floppy, options ·
`Tests` automatic tests · `Tools` helper scripts and comparison tests.
