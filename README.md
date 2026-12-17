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

## Reading Pro Tools tracks

**Live (Mackie Control):**
1. Mac: Audio MIDI Setup → MIDI Studio → IAC Driver → tick *Device is online*, add ports **PT to Page** and **Page to PT**. (Windows: use loopMIDI to create the same two ports.)
2. Pro Tools: Setup → Peripherals → MIDI Controllers → Type **MackieControl**, Receive From *Page to PT*, Send To *PT to Page*.
3. In the app: **Read Pro Tools tracks** → Allow MIDI → Read tracks.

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
