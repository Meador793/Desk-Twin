# DeskTwin

A desktop companion for analog consoles used with **Pro Tools**. Pick your desk (SSL, AMS Neve, API, Audient, Rupert Neve Designs, Harrison, Trident, Toft, Soundcraft, Allen & Heath, Mackie, Yamaha, Behringer: 37 models over 12 channels) or enter any channel, bus and aux count.

- **Channels**: blank strips ("Channel 1", "Channel 2"…) that label themselves from your Pro Tools tracks, with a recall sheet per channel (mic gain, 48V, phase, HPF, EQ, aux sends, bus routing, fader, notes).
- **Live meters** from the audio interface Pro Tools uses.
- **Buses → Pro Tools**: the 24 multitrack buses mapped to interface inputs and Pro Tools tracks.
- **Diagnostics**: pick only the channels a session uses and run a 3-second check for no signal, low or hot level, clipping, mains hum, DC offset, mutes, faders at −∞ and mapping mistakes. Each result shows where in the signal flow the fault probably is.
- **Activity log** of every change.

Analog desks can't be remote-controlled, so the app can't move the desk. It keeps a recall of what's set on the desk and listens to what reaches the interface.

## Download

Buy and download at the DeskTwin website. Builds for Mac Apple Silicon, Mac Intel and Windows are attached to this private repo's releases and served to paying customers only.

## DeskTwin Link plugin (VST3, AU; AAX pending signing)

`plugin/` is a JUCE 8 pass-through plugin. Insert it on each track you record from the desk: it reads the DAW's track name and colour plus the track level, and sends them to the DeskTwin app over UDP on `127.0.0.1:47800` (the app replies so the plugin can show LINKED). Build locally with `cmake -S plugin -B build && cmake --build build --target DeskTwinLink_All`; `-DDT_SNAPSHOT=ON` adds a self-test that also renders the plugin window to a PNG.

AAX builds but Pro Tools only loads it once it's signed with PACE's tools (free through Avid's developer program), so release zips carry VST3/AU only for now. VST2 isn't offered: Steinberg no longer licenses its SDK.

## Reading DAW tracks (any DAW, kept in sync mid-session)

**Live (Mackie Control):**
1. Mac: Audio MIDI Setup → MIDI Studio → IAC Driver → tick *Device is online*, add ports **To DeskTwin** and **From DeskTwin**. (Windows: loopMIDI, same two names.)
2. Add a Mackie Control surface in your DAW (the app's **Read DAW tracks** dialog shows the exact menu path for Pro Tools, Logic, Live, Cubase/Nuendo, Studio One, FL Studio, REAPER, Bitwig and Digital Performer).
3. In the app: **Read DAW tracks** → pick your DAW → Allow MIDI → Read tracks. With *Keep in sync* on, the app re-reads every 10 s: new tracks take the next free channel, removed tracks free theirs.

Mackie Control only carries 6-character names. For full names, use **File → Export → Session Info as Text** (with Track EDLs) and load the file in the same dialog.

Tracks are applied to channels in session order. Change any channel's track in its recall sheet.

## Build it yourself

```
npm install
npm start           # run
npm run dist:mac    # Mac arm64 + x64
npm run dist:win    # Windows x64
```

Every push to `main` builds all three on GitHub Actions and attaches them to the release for the version in `package.json`.
