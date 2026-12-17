## Downloads

| Computer | File |
|---|---|
| Mac with Apple Silicon (M1–M4 and later) | `ASP8024-HE-Console-…-mac-arm64.dmg` |
| Mac with Intel | `ASP8024-HE-Console-…-mac-x64.dmg` |
| Windows (installer) | `ASP8024-HE-Console-…-win-x64.exe` (Setup) |
| Windows (no install) | the portable `.exe` |

### First launch on a Mac
The app isn't signed with an Apple Developer ID, so macOS blocks it the first time. Drag it to Applications, then run this once in Terminal:

```
xattr -cr "/Applications/ASP8024-HE Console.app"
```

Allow microphone access when asked. That's how the app reads your audio interface's inputs.

### First launch on Windows
SmartScreen may say "Windows protected your PC". Click **More info → Run anyway**.
