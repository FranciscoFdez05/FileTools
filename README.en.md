<p align="center">
	<a href="README.md"><img src="https://img.shields.io/badge/Espa%C3%B1ol-30363D?style=for-the-badge" alt="Leer en español" /></a>
	<a href="README.en.md"><img src="https://img.shields.io/badge/English-238636?style=for-the-badge" alt="English (current language)" /></a>
</p>

<p align="center">
	<img src="docs/icon.png" alt="FileTools logo" width="140" />
</p>

<h1 align="center">FileTools</h1>

<p align="center">
	<a href="https://github.com/FranciscoFdez05/FileTools/releases/latest"><img src="https://img.shields.io/badge/version-1.4.0-3DDC97" alt="Version 1.4.0" /></a>
	<a href="https://github.com/FranciscoFdez05/FileTools/actions/workflows/build.yml"><img src="https://img.shields.io/github/actions/workflow/status/FranciscoFdez05/FileTools/build.yml?branch=main&label=CI&logo=github" alt="Build and test status" /></a>
	<a href="LICENSE"><img src="https://img.shields.io/badge/license-MIT-blue" alt="MIT license" /></a>
</p>

<p align="center">
	<img src="https://img.shields.io/badge/Windows-10%20%7C%2011-0078D4" alt="Runs on Windows 10 and 11" />
	<img src="https://img.shields.io/badge/architecture-x64%20%7C%20x86%20%7C%20ARM64-6E7681" alt="x64, x86 and ARM64 architectures" />
	<img src="https://img.shields.io/badge/C%2B%2B-20-00599C" alt="Written in C++20" />
</p>

FileTools converts, edits and manages files when you drag them onto a glass wheel that appears next to the cursor. It is a native Windows app for people who work with images, PDFs, documents, audio or video every day and don't want to open a different program for each task. Everything is processed on your own computer, by a single `.exe`, with an interface in Spanish and English.

> [!NOTE]
> FileTools is an independent project. It is not an official Microsoft product and is not endorsed by that company.

<p align="center">
	<img src="assets/preview.en.png" alt="FileTools conversion wheel open over the image editor" width="840" />
</p>

## ✨ Features ✨

| Type | Convert to | Tools |
|---|---|---|
| **Images** (JPG, PNG, WEBP, HEIC, TIFF, AVIF, BMP, GIF, ICO, SVG) | JPG, PNG, WEBP, HEIC, TIFF, AVIF, BMP, SVG (vectorise), PDF, DOCX | Compress, clean metadata, edit, annotate, backdrop, remove background, crop, resize, redact, rotate, extract text (OCR) |
| **PDF** | DOCX, JPG, PNG, TXT, MD | Compress, split, merge (PDFs and images), rotate, redact, extract text, clean metadata |
| **Documents** (TXT, MD, HTML, DOCX and any text file) | DOCX, TXT, MD, HTML, PDF | Merge, count words, hash, clean metadata |
| **Audio** | MP3, M4A, WAV, FLAC, OGG, OPUS, AIFF, WMA | Compress, normalise, mono, remove silences, clean metadata |
| **Video** | MP4, MOV, MKV, WEBM, AVI, WMV, GIF, MP3 | Compress, mute, extract audio, GIF, rotate, frame, clean metadata |
| **Archives** (ZIP, TAR, TAR.GZ, 7Z, RAR) and folders | ZIP, TAR, TAR.GZ | Extract, hash, folder size |
| **Any other file** | ZIP, TAR, TAR.GZ | Hash, clean metadata |

- **Actions** for any file or folder: copy, copy path, move, ZIP, open a terminal, float, share, open with, info and hash. **Float** leaves a card on screen so you can drag the files later.
- **PDFs without quality loss:** merging, splitting, rotating and cleaning copy the pages as they are, and text stays text.
- **Redact with review:** OCR marks e-mails, phones, numbers, IBANs and links; you remove or add areas before saving the copy.
- **Send to another device** on the same network with a link or a QR code, or over Bluetooth and Nearby sharing.
- **Image editor** with adjustments, annotations, cropping, resizing and background removal.
- **Launcher** (Ctrl+Shift): screenshots and up to seven programs of your own, no files needed.
- **Hashes and metadata** in a window where you can check a hash, search tags and create a clean copy.
- **Progress on the wheel:** percentage, one-click cancel and the last 10 results in the tray menu.
- **Command line** to run the same conversions without an interface.

## 🖥 Requirements

**To use it:** Windows 10 (1809) or Windows 11, on x64, x86 or ARM64 processors. Everything else is optional; if a component is missing, FileTools tells you what to install.

| For | You need |
|---|---|
| Audio and video | [ffmpeg](https://ffmpeg.org): `winget install Gyan.FFmpeg`, or `ffmpeg.exe` next to `FileTools.exe` |
| HEIC | “HEIF Image Extensions” and “HEVC Video Extensions” from Microsoft Store |
| Removing backgrounds | Windows 10 2004 or later |
| OCR (extracting text, redacting, scanned PDFs) | A Windows language with optical character recognition; it usually comes with the display language |
| All the metadata and cleaning more formats | [ExifTool](https://exiftool.org): `winget install OliverBetz.ExifTool`, or `exiftool.exe` next to `FileTools.exe` |

**To build it:**

- Visual Studio 2022 or 2026 with the **Desktop development with C++** workload, which includes the Windows SDK and vcpkg.
- CMake 3.21 or later. It usually comes with that workload; if not, `winget install Kitware.CMake`.
- Python 3.9 or later, only for the tests.

## 📦 Installation guide ⚙

Go to the [latest release](https://github.com/FranciscoFdez05/FileTools/releases/latest) and download the file for your processor. Almost every PC is x64.

| Processor | Installer | Portable |
|---|---|---|
| 64-bit Intel or AMD | `x64-setup` | `x64-portable` |
| 64-bit ARM (Snapdragon) | `arm64-setup` | `arm64-portable` |
| 32-bit Windows | `x86-setup` | `x86-portable` |

- **Installer:** doesn't ask for administrator rights and adds FileTools to the Start menu. To update, run the one from the new version; your settings are kept.
- **Portable:** a single `.exe` that works without installing anything. Keep it in a permanent folder and open it.

FileTools stays in the system tray, next to the clock. The files are not digitally signed and Windows SmartScreen may show a warning; `SHA256SUMS`, on the same page, lets you check that they are the originals.

### Building from source

```powershell
git clone https://github.com/FranciscoFdez05/FileTools.git
cd FileTools
.\build.ps1
```

The script finds Visual Studio, CMake and vcpkg, downloads and builds the dependencies, and leaves the program in `build\Release\FileTools.exe`. The other options are in the [documentation](DOCUMENTATION.en.md#building).

## 📋 User guide 🕹

### Getting started

1. Start dragging one or more files and, **without letting go**, press a key:

   | Key | Wheel |
   |---|---|
   | **Shift** | Convert to another format |
   | **Ctrl** | Tools |
   | **Alt** | Actions |

2. Drop the files on an option. You can press another key while dragging to change wheels.
3. The result appears in the centre: **drag it** wherever you want, **click** it to see it in Explorer, or drop it on another option to chain operations.

Conversions and tools always save a copy, such as `photo compressed.jpg`, and leave the original untouched. To cancel a running task, click the centre of the wheel or use the tray menu.

### Shortcuts

| Shortcut | What it does |
|---|---|
| **Ctrl+Alt+Space** | Opens the wheel with the files selected in Explorer. Use the arrows, Enter, Tab and Esc |
| **Ctrl+Shift**, press and release | Opens the Launcher |
| **Ctrl+Alt+S** | Opens the settings |

The Launcher and Ctrl+Alt+Space do nothing while a full-screen game, video or presentation is in the foreground, or a windowed game. If Windows uses Ctrl+Shift to switch keyboard layouts, both things will happen.

### Screenshots

In the Launcher, **Region** lets you drag an area or pick a window with a click; **Window** and **Screen** start with that selection already made. Before confirming, you can adjust it with the handles, move it or use the arrow keys. Then:

| Action | Shortcut |
|---|---|
| Copy to the clipboard | **Ctrl+C** |
| Save as PNG in the Windows screenshots folder | **Ctrl+S** |
| Save and open in the editor | **Ctrl+E** |
| Copy and save at once | **Enter** or double-click |
| Cancel | **Esc** or right-click |

**Add** puts a program in the Launcher. Right-click it to remove it or open its location.

### Redacting

<p align="center">
	<img src="assets/redact.en.png" alt="Redact window with the sensitive data of a sample invoice already marked" width="640" />
</p>

Drag to cover another area and click one to remove it. In a PDF, the pages of the copy are turned into images on purpose, so no text is left under the black areas. OCR can miss things: check the result before sharing it.

### Sending to another device

Choose **Send** on the tools wheel and scan the QR code with your phone's camera, or open the link in a browser on a device **connected to the same network**. The link contains a random key and stops working when you press **Stop** or close the window. Folders are sent as a ZIP.

### Settings

<p align="center">
	<img src="assets/settings.en.png" alt="FileTools settings window" width="640" />
</p>

Open them with **Ctrl+Alt+S**, by clicking the tray icon or by opening `FileTools.exe` again. Changes are saved right away.

| Setting | Default | Options |
|---|---|---|
| Save results in | Next to the original | Next to the original, Downloads or Desktop |
| Conversion quality (JPG, WEBP, AVIF, HEIC) | 100% | 60, 75, 85, 90, 95 or 100%. At 100%, WEBP and AVIF are lossless |
| Start with Windows | Off | On or off |
| Notify when a background task finishes | On | Errors are always reported |
| Notify when there is a new version | On | Asks GitHub once a day at most; it never downloads or installs anything |
| ExifTool | Found automatically | **Choose…** sets where `exiftool.exe` is |
| Image presets | Three, off | Format, quality and maximum size. The ones you turn on appear on the convert wheel |
| Keyboard shortcuts | The ones in the table above | Any combination with Ctrl or Alt |
| Language | Automatic (the Windows one) | Automatic, Spanish or English |

**Compress** always uses its own quality, chosen to reduce size.

### Command line

```powershell
FileTools.exe --run to:webp photo.jpg
FileTools.exe --run preset:webp:80:1920 photo.jpg
FileTools.exe --run tool:compress --log result.txt screenshot.png
FileTools.exe --run tool:hash --log hashes.txt video.mp4
```

All the actions and options are in the [documentation](DOCUMENTATION.en.md#command-line).

### Limitations

- Converting a PDF to DOCX, TXT or MD keeps the text, not the layout (columns, tables, images).
- The text of a redacted PDF can no longer be selected. Changing a signed PDF invalidates its digital signature.
- Compress fails with a message if the result is not smaller than the original.
- Vectorising to SVG works best with logos, icons and drawings; photos come out looking like posters.
- Background removal works best with a clear subject; in cluttered scenes it can leave traces behind.
- The glass effect is computed when the wheel opens; if the background changes while it is open, it is not updated.

### Common problems

| Problem | Solution |
|---|---|
| The wheel doesn't appear | Press the key after you start dragging. It only appears for files, not for text or links |
| Audio and video don't work | Install ffmpeg. There is no need to restart FileTools |
| The other device can't load the page | Check that both are on the same network, that Windows treats it as **private** and that the firewall allows FileTools. If the PC has several networks, use **Change network** |
| “OCR not available” | Add a language with optical character recognition in Windows |
| A shortcut doesn't work | Another app is using it. Change it in the settings |

### Documentation

- [Full documentation](DOCUMENTATION.en.md)
- [Changelog](CHANGELOG.md)

## 🤝 Contributing 🤝

Contributions are welcome: open an [issue](https://github.com/FranciscoFdez05/FileTools/issues) to suggest changes or report bugs, or send a pull request.

Before sending it, check that the project builds and passes the tests:

```powershell
.\build.ps1 -Test
```

To publish a version, its number and `CHANGELOG.md` are updated and a tag such as `v1.4.0` is pushed; GitHub Actions builds, tests and leaves the release as a draft. The full steps are in [Publishing a version](DOCUMENTATION.en.md#publishing-a-version).

## 📜 License

FileTools is released under the [MIT license](LICENSE). It includes two third-party resources:

- [Fluent UI System Icons](https://github.com/microsoft/fluentui-system-icons), by Microsoft, under the [MIT license](res/ICONS-LICENSE.txt).
- The `u2netp` model from [U²-Net](https://github.com/xuebinqin/U-2-Net), under the [Apache 2.0 license](res/U2NET-LICENSE.txt).

**Licences…**, in the tray menu, also shows those of the libraries inside it.

---

<p align="center">Developed with ❤ by <a href="https://github.com/FranciscoFdez05">Francisco</a></p>
