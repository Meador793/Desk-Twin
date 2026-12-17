# DeskTwin

![DeskTwin mixer page: every console channel with green LED meters, a red clipping meter and DAW track names](docs/images/mixer.jpg)

![DeskTwin signal flow troubleshooting page: the setup from sources to console to routing to interface to DAW, with a lane per track marking where the signal stops](docs/images/flow.jpg)

| This Track | Console |
|---|---|
| ![This Track page](docs/images/track.jpg) | ![Console picker](docs/images/console.jpg) |

**[Download the latest release](../../releases/latest)** · **[Website](https://meador793.github.io/Desk-Twin/)**

Free, open-source plug-in (VST3, AU, AAX) for analog consoles. Insert it on each track you record from the desk and every copy shares one view of the whole console:

- **Mixer**: every channel of your console with green/red LED meters, peak hold, clip lamps and the DAW's track names. Tracks you add mid-session appear as soon as DeskTwin is on them.
- **Signal Flow**: a live map of the setup (sources → console → routing → interface → DAW) and a lane per track that marks where the signal stops or breaks, with what to check.
- **This Track**: which desk channel the track comes from (Auto or 1–128), a big meter, and a name box for DAWs that don't pass track names (Studio One).
- **Console**: choose from 36 analog consoles over 12 channels (SSL, AMS Neve, API, Audient, Rupert Neve Designs, Harrison, Trident, Toft, Soundcraft, Allen & Heath, Mackie, Yamaha, Behringer) or any channel count. Nothing is assumed until you pick.

The first copy loaded becomes the hub on `127.0.0.1:47800` (UDP, this computer only); the others report to it and get the whole console back. If the hub's track is removed, another copy takes over. This also works in hosts that run plug-ins in separate processes.

## Formats per DAW

Logic Pro / GarageBand: AU only. Pro Tools: AAX only (needs PACE signing, see `plugin/AAX-README.txt`). Cubase/Nuendo 14+: VST3 (VST2 off by default). Bitwig: VST3 (no AU). Live, FL Studio, REAPER, Studio One, Digital Performer: VST3, or AU on Mac. No VST2: Steinberg no longer licenses it.

## Build it yourself

Mac (Apple Silicon or Intel): `./build-mac.sh` (add `--install` to put the VST3 and AU in place). It makes the universal VST3 + AU zip and the Audient Pro Tools AAX zip in `dist/`.
Windows: `.\build-win.ps1` in PowerShell (add `-Install`).

By hand:

```
cmake -S plugin -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --target DeskTwinLink_All
```

Mac universal: add `-G Xcode -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64"`. A console edition preset to one desk: `-DDT_DESK_NAME="Audient ASP8024-HE" -DDT_DESK_CH=48`. `-DDT_SNAPSHOT=ON` adds a self-test that also renders every page to PNG.

Every push to `main` builds the Mac (universal) and Windows zips plus the Audient AAX edition on GitHub Actions and attaches them to the public release for the version in `VERSION`.

## Website

`docs/` is the GitHub Pages site (Settings → Pages → Deploy from a branch → `main` / `/docs`). `website/` is the same site for Vercel or any static host.

## Licence

DeskTwin is free software under the **GNU AGPL-3.0** (see `LICENSE`), matching JUCE's open-source licence. It uses JUCE 8 (AGPLv3), the VST3 SDK (MIT) and the AAX SDK (GPLv3 option, bundled with JUCE).

Contributions welcome: open an issue or a pull request. Support: bencloudsolutions@gmail.com
