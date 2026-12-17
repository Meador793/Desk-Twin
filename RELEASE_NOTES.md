## Downloads

| Computer | File |
|---|---|
| Mac with Apple Silicon (M1–M4 and later) | `DeskTwin-…-mac-arm64.dmg` |
| Mac with Intel | `DeskTwin-…-mac-x64.dmg` |
| Windows (installer) | `DeskTwin-Setup-…-x64.exe` |
| Windows (no install) | `DeskTwin-Portable-…-x64.exe` |
| DeskTwin Link plugin, Mac (VST3 + AU) | `DeskTwin-Link-…-mac.zip` |
| DeskTwin Link plugin, Windows (VST3) | `DeskTwin-Link-…-win.zip` |

### First launch on a Mac
The app isn't signed with an Apple Developer ID, so macOS blocks it the first time. Drag it to Applications, then run this once in Terminal:

```
xattr -cr "/Applications/DeskTwin.app"
```

Allow microphone access when asked. That's how the app reads your audio interface's inputs.

### First launch on Windows
SmartScreen may say "Windows protected your PC". Click **More info → Run anyway**.
