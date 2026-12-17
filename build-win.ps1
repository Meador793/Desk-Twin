# Builds DeskTwin VST3 on Windows. Output: .\dist\DeskTwin-<v>-win.zip
# Needs Visual Studio 2022 (with "Desktop development with C++") and CMake, plus Git.
# Run in PowerShell from this folder:  .\build-win.ps1   (add -Install to copy into C:\Program Files\Common Files\VST3)
param([switch]$Install)
$ErrorActionPreference = "Stop"
Set-Location $PSScriptRoot
if (-not (Get-Command cmake -ErrorAction SilentlyContinue)) { throw "CMake is missing. Install it from cmake.org (tick 'Add to PATH'), then run this again." }
$v = Get-Content VERSION
Write-Host "== Building DeskTwin VST3. The first build downloads JUCE and takes several minutes."
cmake -S plugin -B build
cmake --build build --config Release --target DeskTwinLink_VST3
Remove-Item -Recurse -Force dist -ErrorAction SilentlyContinue
New-Item -ItemType Directory dist\win | Out-Null
Copy-Item -Recurse "build\DeskTwinLink_artefacts\Release\VST3\DeskTwin.vst3" dist\win\
Copy-Item plugin\INSTALL.txt dist\win\
Compress-Archive -Path dist\win\* -DestinationPath "dist\DeskTwin-$v-win.zip"
Write-Host "== Done: $PWD\dist\DeskTwin-$v-win.zip"
if ($Install) {
  Copy-Item -Recurse -Force dist\win\DeskTwin.vst3 "C:\Program Files\Common Files\VST3\"
  Write-Host "== Installed. Rescan plug-ins in your DAW."
}
