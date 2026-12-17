# Building DeskTwin

Only needed if you want to change the code. Everyone else: use the [downloads](README.md#download).

Mac (Apple Silicon or Intel): `./build-mac.sh` (add `--install` to put the VST3 and AU in place). It makes the universal VST3 + AU zip and the Audient Pro Tools AAX zip in `dist/`.
Windows: `.\build-win.ps1` in PowerShell (add `-Install`).

By hand:

```
cmake -S plugin -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --target DeskTwinLink_All
```

Mac universal: add `-G Xcode -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64"`. A console edition preset to one desk: `-DDT_DESK_NAME="Audient ASP8024-HE" -DDT_DESK_CH=48`. `-DDT_SNAPSHOT=ON` adds a self-test that also renders every page to PNG.

Every push to `main` builds the Mac (universal) and Windows zips plus the Audient AAX edition on GitHub Actions and attaches them to the public release for the version in `VERSION`.

