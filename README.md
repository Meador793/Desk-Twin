# DeskTwin

![DeskTwin mixer page: every console channel with green LED meters, a red clipping meter and DAW track names](docs/images/mixer.jpg)

![DeskTwin signal flow troubleshooting page: the setup from sources to console to routing to interface to DAW, with a lane per track marking where the signal stops](docs/images/flow.jpg)

![DeskTwin patch bay page: four quick-setup choices fill in every channel's patch point and interface input, with any channel editable](docs/images/patch.jpg)

| This Track | Console |
|---|---|
| ![This Track page](docs/images/track.jpg) | ![Console picker](docs/images/console.jpg) |

**[Download](#download)** · **[Website](https://meador793.github.io/Desk-Twin/)**

Free, open-source plug-in (VST3, AU, AAX) for analog consoles. Insert it on each track you record from the desk and every copy shares one view of the whole console:

- **Mixer**: every channel of your console with green/red LED meters, peak hold, clip lamps and the DAW's track names. Tracks you add mid-session appear as soon as DeskTwin is on them.
- **Signal Flow**: a live map of the setup (sources → console → routing → interface → DAW) and a lane per track that marks where the signal stops or breaks, with what to check.
- **Patch Bay**: map your patch bay with four choices (wired direct or normalled / half-normalled / not normalled, jacks per row, the row channel 1 is on, the interface input it feeds). Every channel fills in; type over any channel wired differently. Signal Flow then names the exact jack and interface input to check. Saved with the session and shared by every copy.
- **This Track**: which desk channel the track comes from (Auto or 1–128), a big meter, and a name box for DAWs that don't pass track names (Studio One).
- **Console**: choose from 36 analog consoles over 12 channels (SSL, AMS Neve, API, Audient, Rupert Neve Designs, Harrison, Trident, Toft, Soundcraft, Allen & Heath, Mackie, Yamaha, Behringer) or any channel count. Nothing is assumed until you pick.

The first copy loaded becomes the hub on `127.0.0.1:47800` (UDP, this computer only); the others report to it and get the whole console back. If the hub's track is removed, another copy takes over. This also works in hosts that run plug-ins in separate processes.

## Download

No building needed: download the zip for your computer, unzip it and copy the plug-in into place. A plug-in is compiled separately for Mac and Windows, so pick the one for your computer.

| Computer | Download | Works in |
|---|---|---|
| **Mac** (Apple Silicon and Intel) | **[DeskTwin-Mac.zip](https://github.com/Meador793/Desk-Twin/releases/latest/download/DeskTwin-Mac.zip)** | Logic, GarageBand (AU) · Ableton, Cubase, FL Studio, Studio One, REAPER, Bitwig and more (VST3) |
| **Windows** (64-bit) | **[DeskTwin-Windows.zip](https://github.com/Meador793/Desk-Twin/releases/latest/download/DeskTwin-Windows.zip)** | Ableton, Cubase, FL Studio, Studio One, REAPER, Bitwig and more (VST3) |
| **Pro Tools** (Mac and Windows) | **[DeskTwin-AAX.zip](https://github.com/Meador793/Desk-Twin/releases/latest/download/DeskTwin-AAX.zip)** | Pro Tools (AAX). Loads once Avid/PACE signing is done |

**Install on Mac:** copy `DeskTwin.vst3` to `~/Library/Audio/Plug-Ins/VST3/` and `DeskTwin.component` to `~/Library/Audio/Plug-Ins/Components/`, then restart your DAW.
**Install on Windows:** copy the `DeskTwin.vst3` folder to `C:\Program Files\Common Files\VST3\`, then restart your DAW.
**Install for Pro Tools:** copy `DeskTwin.aaxplugin` from the `Mac` or `Windows` folder to Pro Tools' Plug-Ins folder (see `AAX-README.txt` in the zip).

Then insert DeskTwin on each track you record from the desk and pick your console on the CONSOLE page. All versions: [Releases](../../releases).

**Which tracks get DeskTwin**

| Track | DeskTwin? |
|---|---|
| Audio tracks recording a console channel (kick, snare, vocal...) | **Yes**, one per track, in the first insert slot |
| Audio track recording a desk bus or a hardware synth through the desk | **Yes**, and set its desk channel on THIS TRACK |
| Master track | No. It's the whole mix, so it can't point to a channel |
| Instrument / MIDI tracks (software instruments) | No. They never pass through the console |
| Buses, aux and effect returns inside the DAW | No |

## Formats per DAW

Logic Pro / GarageBand: AU only. Pro Tools: AAX only (needs PACE signing, see `plugin/AAX-README.txt`). Cubase/Nuendo 14+: VST3 (VST2 off by default). Bitwig: VST3 (no AU). Live, FL Studio, REAPER, Studio One, Digital Performer: VST3, or AU on Mac. No VST2: Steinberg no longer licenses it.

## Website

`docs/` is the GitHub Pages site (Settings → Pages → Deploy from a branch → `main` / `/docs`). `website/` is the same site for Vercel or any static host.

## For developers

You only need this to change the code: see [BUILDING.md](BUILDING.md).

## Licence

DeskTwin is free software under the **GNU AGPL-3.0** (see `LICENSE`), matching JUCE's open-source licence. It uses JUCE 8 (AGPLv3), the VST3 SDK (MIT) and the AAX SDK (GPLv3 option, bundled with JUCE).

Contributions welcome: open an issue or a pull request. Support: bencloudsolutions@gmail.com
