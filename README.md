<img src="installer/mark.png" alt="ORTHO aperture" width="88">

# ORTHO Beta

A native photographic film processor for Windows x64. Open a photograph, choose a profile and export at the original oriented resolution. Processing runs locally on the CPU.

**[Download Windows setup](https://github.com/iamthearchitekt/ortho/raw/refs/heads/main/dist/ORTHO-Beta-Setup-x64.exe)** · [Transfer ZIP with portable app](https://github.com/iamthearchitekt/ortho/raw/refs/heads/main/dist/ORTHO-Beta-Windows-x64.zip) · [SHA-256 checksums](dist/SHA256SUMS.txt)

## Install or run from a folder

Use Windows 10 or 11 x64. Save any edits and close ORTHO before upgrading. The wizard installs for the current user in `%LOCALAPPDATA%\Programs\ORTHO` by default. Desktop and Start menu shortcuts are optional. Remove the installed copy through Windows Settings → Apps.

For a portable copy, extract the entire ZIP and open `Portable\ORTHO.exe`. No separate compiler, browser or Python installation is required. This beta is unsigned. Windows may show an unknown publisher warning.

## Work with photographs

Drop a JPEG, PNG, TIFF or BMP into ORTHO or press Ctrl+O. The full frame stays visible. Select a look at the top right. Adjustments carry over to the next image. Selecting another profile resets the sliders. Double-click a slider to reset it. Use Ctrl+Z and Ctrl+Y for undo and redo. Ctrl+S exports PNG, JPEG or TIFF.

Output is 8 bits per channel. Keep your original files. RAW development, metadata transfer and custom output ICC profiles are outside this beta.

## Twelve profiles

- Four ILFORD ORTHO PLUS approximations covering daylight and tungsten with two development curves each
- Werwulf, an independent cinematic interpretation with adaptive colour and fixed grain
- Orthochromatic, Actinic / Collodion, Infrared-inspired, Panchromatic and Spectral
- Neutral monochrome and Color baseline

See the [profile guide](LOOKS.md) and [calibration notes](CALIBRATION.md). The film models have not been validated against matched physical exposures. Grain is estimated. RGB inputs contain no measured infrared channel.

## Build

Use an x64 Visual Studio developer prompt with MSVC and the Windows SDK. Run `Source\build.cmd` to build the app and run the processing and preview tests. To build the wizard and ZIP, install Inno Setup 6.7 or later in the 6.x series and run `.\package.ps1` from PowerShell on Windows. The packaging script also accepts an explicit `-Compiler` path. The packaged executable uses the static C runtime.
