# DeskTwin

![DeskTwin mixer page: every console channel with green LED meters, a red clipping meter and channel names](docs/images/mixer.jpg)

![DeskTwin signal flow troubleshooting page: the setup from sources to console to routing to interface to DAW, with a lane per channel marking where the signal stops](docs/images/flow.jpg)

![DeskTwin virtual patch bay: rows of jacks like the real bay, color-coded patch cables for re-patched channels, and outboard gear (LA-2A, 1176LN, EQP-1A) cabled into each channel's chain](docs/images/patch.jpg)

| Input | Console |
|---|---|
| ![Input page: listen to the audio interface or to this track's channels](docs/images/input.jpg) | ![Console picker](docs/images/console.jpg) |

**[Download](#download)** · **[Website](https://meador793.github.io/Desk-Twin/)**

Free, open-source plug-in (VST3, AU, AAX) for analog consoles. Insert it **once**, on any track, and it meters every channel of your console. The window is resizable, so the bay and meters can fill a big screen:

- **Mixer**: every channel of your console with green/red LED meters, peak hold and clip lamps. Click a name to name a channel. A channel lights up as soon as it gets signal, so sources added mid-session appear on their own.
- **Signal Flow**: a live map of the setup (sources → console → outputs → patch bay → interface) and a lane per channel in use that marks where the signal stops or breaks, with what to check.
- **Setup check**: compares your setup (console, patch bay, interface inputs, outboard gear) with what the interface actually hears, flags mistakes and says how to fix them. For example: a re-patch that cuts off a channel you're using, two cables into one input, a channel patched past the interface's last input, a channel that went quiet just as another input came alive ("likely a cable in the wrong jack: move it to input 13"), or one 1176 on two channels at once.
- **Knows which channels you use, without naming them**: a channel counts as in use once it has had signal (so if it goes quiet it's flagged as a drop-out, not forgotten), when desk hiss shows its path is live (then DeskTwin knows the path works and says to check the source), or when you've patched it or given it outboard gear. Names are optional.
- **Patch Bay**: a virtual mirror of your studio's patch bay. Set it up with four choices (wired direct, normalled, half-normalled or not normalled; jacks per row; the row channel 1 is on; the interface input it feeds) and the bay is drawn jack for jack, with color-coded patch cables wherever a channel is re-patched or needs a cable. Drag a cable to re-patch. Add **outboard gear** from a built-in catalog of well-known units (Neve 1073, API 512c, UA 1176LN, LA-2A, Pultec EQP-1A, SSL Bus Compressor, Distressor, Manley Massive Passive and more: 91 units in all, or type your own) to any channel; it's cabled into that channel's chain on the bay, and Signal Flow names the chain to check. Saved with the session.
- **Input**: where DeskTwin listens. **Audio interface** (default): it reads the interface's inputs alongside your DAW, in any DAW. **This track's channels**: route your inputs into one wide track (REAPER, Pro Tools) for DAWs that keep the interface to themselves.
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

Then insert DeskTwin **once** on any track, pick your console on the CONSOLE page and your interface on the INPUT page. All versions: [Releases](../../releases).

**One copy is all you need.** Put DeskTwin on any one track (an empty audio track works). Don't add it to other tracks: a single copy meters every console channel.

**If your DAW keeps the interface to itself** (Pro Tools often does), or your Windows driver can't be shared, choose **This track's channels** on the INPUT page: make DeskTwin's track as wide as your console and route interface input 1 to channel 1, input 2 to channel 2, and so on.

## Formats per DAW

Logic Pro / GarageBand: AU only. Pro Tools: AAX only (needs PACE signing, see `plugin/AAX-README.txt`). Cubase/Nuendo 14+: VST3 (VST2 off by default). Bitwig: VST3 (no AU). Live, FL Studio, REAPER, Studio One, Digital Performer: VST3, or AU on Mac. No VST2: Steinberg no longer licenses it.

## Website

`docs/` is the GitHub Pages site (Settings → Pages → Deploy from a branch → `main` / `/docs`). `website/` is the same site for Vercel or any static host.

## For developers

You only need this to change the code: see [BUILDING.md](BUILDING.md).

## Licence

DeskTwin is free software under the **GNU AGPL-3.0** (see `LICENSE`), matching JUCE's open-source licence. It uses JUCE 8 (AGPLv3), the VST3 SDK (MIT) and the AAX SDK (GPLv3 option, bundled with JUCE).

Contributions welcome: open an issue or a pull request. Support: bencloudsolutions@gmail.com
