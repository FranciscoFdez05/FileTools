# FileTools documentation

This document covers how FileTools works inside and all its options. To start using it, read the [README](README.en.md). [Leer en español](DOCUMENTACION.md).

- [Architecture](#architecture)
- [Project structure](#project-structure)
- [How each part works](#how-each-part-works)
- [Configuration](#configuration)
- [Command line](#command-line)
- [Send server](#send-server)
- [Building](#building)
- [Tests](#tests)
- [Publishing a version](#publishing-a-version)
- [Icons and resources](#icons-and-resources)

## Architecture

FileTools is a single Win32 executable in C++20, statically linked. It has no service or database. The installer only copies the executable and creates the shortcuts.

- **Resident process.** `main.cpp` creates a hidden window, the tray icon and two global low-level hooks (mouse and keyboard). There is only one instance: opening the program again shows the settings of the one already running.
- **Interface.** The wheel is a window with per-pixel transparency, drawn with GDI+ over a capture of what lies beneath it. The other windows (editor, redaction, information, send, settings) are independent.
- **Actions.** `actions.cpp` decides which options each type of file offers and runs them. Conversions go on a worker thread; the ones that open dialogs or use the clipboard, on the interface thread.
- **External processes.** ffmpeg, ExifTool and Windows' `tar.exe` run hidden inside a *job object*, so they end if the task is cancelled or FileTools is closed.

A conversion goes through these steps:

1. The mouse hook detects a drag and the keyboard hook, the key.
2. An invisible window under the cursor checks that files are being dragged. If it is text, a link or something else, nothing is shown.
3. The wheel appears with the options from `ActionsFor`. On drop, `RunAction` does the work.
4. The result is written under a temporary name (`name.filetools-tmp.ext`) and renamed when finished. If the task is cancelled or fails, it is deleted.
5. The wheel shows the result. If it is already closed, a notification does.

### Dependencies

| Library | Use | If missing at build time |
|---|---|---|
| qpdf | Editing PDFs and reading their text | It doesn't build |
| libwebp | Reading and writing WEBP | WEBP disappears from the wheel |
| libavif (with aom) | Reading and writing AVIF | AVIF disappears from the wheel |
| lunasvg | Drawing SVG | Direct2D is used, which doesn't support `<pattern>`, `<mask>`, `<marker>` or `<style>` |

Windows provides the rest: WIC (images), Windows.Data.Pdf (drawing PDFs), Windows.Media.Ocr (OCR), Windows ML (background removal), WinHTTP (new version notice) and Winsock (sending).

## Project structure

| Path | Contents |
|---|---|
| [src/main.cpp](src/main.cpp) | Tray, global hooks, shortcuts and command line |
| [src/wheel.cpp](src/wheel.cpp) | Wheel: window, glass, drop target and result |
| [src/actions.cpp](src/actions.cpp) | Catalogue of actions per file type and their execution |
| [src/common.cpp](src/common.cpp) | Utilities, temporary files, external processes and settings in the Registry |
| [src/i18n.cpp](src/i18n.cpp) | English texts; the key is the Spanish text |
| [src/image.cpp](src/image.cpp) | Images with WIC, libwebp and libavif |
| [src/editor.cpp](src/editor.cpp) | Image editor |
| [src/bgremove.cpp](src/bgremove.cpp) | Background removal: U²-Net with Windows ML and edge refinement |
| [src/vectorize.cpp](src/vectorize.cpp) | Vectorising images to SVG |
| [src/svg.cpp](src/svg.cpp) | Drawing SVG with lunasvg (Direct2D as fallback) |
| [src/svgtext.cpp](src/svgtext.cpp) | SVG text with DirectWrite when Direct2D is used |
| [src/pdf.cpp](src/pdf.cpp) | Drawing PDFs and PDF writer |
| [src/pdfedit.cpp](src/pdfedit.cpp) | Merging, splitting, rotating, cleaning and compressing PDFs with qpdf |
| [src/pdftext.cpp](src/pdftext.cpp) | Extracting the text embedded in a PDF |
| [src/ocr.cpp](src/ocr.cpp) | OCR and detection of sensitive data |
| [src/redact.cpp](src/redact.cpp) | Window to review the redaction |
| [src/docs.cpp](src/docs.cpp) | DOCX, Markdown, HTML, TXT and text PDFs |
| [src/zip.cpp](src/zip.cpp) | ZIP reader and writer for Office documents |
| [src/media.cpp](src/media.cpp) | ffmpeg and `tar.exe` |
| [src/fileinfo.cpp](src/fileinfo.cpp) | Hashes, metadata and cleaning of Office documents |
| [src/infopanel.cpp](src/infopanel.cpp) | Hash and metadata window |
| [src/fileserver.cpp](src/fileserver.cpp) | HTTP server for downloads from the local network |
| [src/sendpanel.cpp](src/sendpanel.cpp) | Send window |
| [src/qrcode.cpp](src/qrcode.cpp) | QR code generator |
| [src/capture.cpp](src/capture.cpp) | Screenshots |
| [src/launcher.cpp](src/launcher.cpp) | Launcher programs |
| [src/settingspanel.cpp](src/settingspanel.cpp) | Settings window |
| [src/history.cpp](src/history.cpp) | Recent results |
| [src/update.cpp](src/update.cpp) | New version notice |
| [src/floatshelf.cpp](src/floatshelf.cpp) | Floating cards |
| [src/shellutil.cpp](src/shellutil.cpp) | Thumbnails, clipboard, Explorer, sharing and game detection |
| [src/gfx.cpp](src/gfx.cpp), [src/glass.cpp](src/glass.cpp) | Shared drawing code and glass style |
| [res/](res/) | Icon, manifest, executable version, icon font and `u2netp.onnx` model |
| [tests/](tests/) | End-to-end tests and translation check |
| [packaging/](packaging/) | Installer, release files and winget manifests |
| [.github/workflows/build.yml](.github/workflows/build.yml) | Building, testing and publishing |
| `assets/`, `docs/` | Images for the documentation |

## How each part works

### Wheel

- A key pressed too early is retried for 400 ms, because some apps take a moment to start the drag.
- The result stays on the wheel for 90 seconds; a message without files, 4.5, and an error, 7.
- The percentage follows the steps of the task and ffmpeg's own progress.
- The tray menu remembers the last 10 results that still exist.

### Images

- **Converting** uses the quality from the settings. At 100%, WEBP and AVIF are lossless and JPG and HEIC use top quality, JPG without chroma subsampling.
- **Compress** reduces the long side to 2560 px at most and saves at quality 72; PNGs get a 256-colour palette. BMP, TIFF and GIF are saved as JPG, or as PNG if they have transparency.
- **Backdrop** places the image on a gradient, with rounded corners and a shadow.
- **SVG input:** drawn at 2048 px on the long side, or up to 8192 if the SVG is larger. Common Linux fonts (Liberation, DejaVu) are replaced by their Windows equivalents.
- **Vectorising** reduces the image to 1600 px and to a palette of up to 16 colours, traces the outline of each area and turns it into lines and curves. Transparency is kept.

### Image editor

| Tab | Contents |
|---|---|
| **Settings** | Brightness, contrast, saturation, temperature, sharpness, rotate and flip |
| **Annotate** | Pen, highlighter, arrow, rectangle, ellipse and text, with colour and thickness |
| **Crop** | Free, original, 1:1, 4:3, 16:9 or 9:16, and automatic border detection |
| **Background** | Background removal with **Threshold** and **Soft edge** |
| **Size** | Handles, a 10 to 400% slider and fixed percentages (25, 50, 75, 150, 200 and 400%) |

- In **Size**, the corners keep the proportions and the sides change only the width or the height. A dashed line marks the original size. With an active crop, the cropped area is resized. The maximum is 16384 px per side.
- The tabs can be combined. The copy is saved at full resolution as `name edited.ext`, `name resized.ext` if it was only resized, or `name no background.png` if the background was removed.
- Shortcuts: **Ctrl+Z** undoes, **Ctrl+S** or **Enter** saves and **Esc** closes.

### Removing the background

The `u2netp` model, the light version of [U²-Net](https://github.com/xuebinqin/U-2-Net), is embedded in the executable and runs locally. It works at 320 × 320 px; the edge is then refined with a higher-resolution version of the image to keep details such as hair. On a 2400 × 1600 px photo it takes about one second.

- **Threshold** decides how much of the uncertain area is removed: raise it to remove more background and lower it to keep more of the subject.
- **Soft edge** goes from a sharp cut to a blurred outline.

Both go from 0 to 100, start at 50 and are remembered.

### PDF

| Operation | How it is done |
|---|---|
| Merge, split, rotate and clean | qpdf copies the pages without turning them into images |
| Compress | Reduces images to 1600 px and quality 65 if that makes them smaller, and packs the file. The text doesn't change |
| Convert to JPG or PNG | Every page at 300 dpi. If there are several, in a folder |
| Extract text and convert to DOCX, TXT or MD | Uses the PDF's own text. OCR only reads pages with no text or whose fonts don't allow extracting it |
| Redact | Turns the pages into images at 200 dpi |

When merging, files are sorted by name as in Explorer.

### Redaction

It marks e-mails, phones and long runs of digits, IBANs, Spanish DNI and NIE numbers, numbers of four or more digits and web addresses. In the window, **Ctrl+Z** undoes, **PgUp** and **PgDn** change page, **Ctrl+S** or **Enter** saves and **Esc** closes. The areas are slightly see-through so you can check them; in the copy they are solid black.

### Hash and Info

- **Hash** computes MD5, SHA-1, SHA-256 and SHA-512. For a folder, of every file inside it, up to 2000. Pasting a hash in the box at the top checks whether it matches.
- **Info** shows the file's data (size, dates, attributes and where it was downloaded from), the Windows properties and, with ExifTool, all its tags: EXIF, GPS, XMP, IPTC, QuickTime, ID3, PDF and others. It takes up to 20 files at a time. You can search, and **Remove metadata** creates a clean copy.
- Double-clicking a row copies its value, **Copy** copies the selected rows and **Copy all**, the table.

### Cleaning metadata

**Clean** saves `name no metadata.ext`:

| Type | How |
|---|---|
| JPG and PNG | Without recompressing; keeps the colour profile. A JPG with an orientation tag uses the method in the next row |
| Other images | With ExifTool if it is installed; if not, they are re-encoded |
| Audio and video | ffmpeg copies the tracks without re-encoding and drops tags, chapters and GPS. Without ffmpeg, ExifTool is used |
| Office and OpenDocument (DOCX, XLSX, PPTX, ODT…) | The properties are emptied: author, company, dates, template and others |
| PDF | The pages are copied to a new document, without properties, XMP or earlier versions |
| Everything else | ExifTool, for the formats it can write |

The copy also drops the download origin that Windows stores next to files downloaded from the Internet.

### Audio and video

Everything goes through ffmpeg. **Compress** produces an MP4 (H.264, CRF 28, 1920 px wide at most) or an MP3 at 128 kb/s, and discards the result if it is larger than the original. **Normalise** sets the volume to −16 LUFS.

`ffmpeg.exe` is looked for, in this order, in the FileTools folder and its `bin` subfolder, on the PATH, in the winget links, in `Program Files\ffmpeg\bin` and in `C:\ffmpeg\bin`. ExifTool is looked for first in the path chosen in the settings, then in the same places and in its usual installation folders. This is checked on every use, so there is no need to restart after installing them.

### Archives

Windows' `tar.exe` is used (10 1803 or later), which also opens 7Z, RAR, GZ, BZ2 and XZ. If it doesn't support a name, for example in another alphabet, the message says so.

### Launcher and screenshots

- Ctrl+Shift only counts if released within half a second and with no other key, mouse button or mouse wheel in between. Shortcuts such as Ctrl+Shift+T keep working. It doesn't open during a drag.
- The capture freezes every monitor. The arrow keys move the selection 1 px, or 10 with Shift; with Ctrl they move the right or bottom edge. The size in pixels is shown above it.
- The file is named `Screenshot YYYY-MM-DD HH.MM.SS.png` and goes to the Windows screenshots folder, or to Downloads or the Desktop if the settings say so.
- It accepts `.exe` files and shortcuts. The dialog opens in the Start menu programs folder.
- Game detection combines Windows' full-screen signal, the window size, a confined mouse and the list of games that Windows keeps.

### Tray menu

Right-clicking the icon opens a menu with the settings, the help, the recent results, where to save, the quality, start with Windows, close floating cards, the licences and quit. With running tasks it also lets you cancel them.

### New version notice

This is the only Internet connection FileTools makes on its own. Once a day at most, it asks the GitHub API for the latest release and compares its number. It doesn't download or install anything or send any data about your files, and it announces each version only once.

## Configuration

Settings are stored in the Registry, in `HKEY_CURRENT_USER\Software\FileTools`. To go back to the defaults, close FileTools and delete that key.

| Value | Type | Default | Contents |
|---|---|---|---|
| `OutputMode` | DWORD | 0 | 0 next to the original, 1 Downloads, 2 Desktop |
| `Quality` | DWORD | 100 | Conversion quality, from 30 to 100 |
| `StartWithWindows` | DWORD | 0 | Start with Windows |
| `Notifications` | DWORD | 1 | Notify when a background task finishes |
| `CheckUpdates` | DWORD | 1 | Notify about new versions |
| `Language` | DWORD | 0 | 0 the Windows one, 1 Spanish, 2 English |
| `WheelHotkey` | DWORD | Ctrl+Alt+Space | Modifiers in the high word and virtual key in the low word |
| `SettingsHotkey` | DWORD | Ctrl+Alt+S | Same as above |
| `LauncherHotkey` | DWORD | Ctrl+Shift | Same; without a key it means press and release |
| `Welcomed` | DWORD | 0 | 1 once the welcome message has been shown |
| `Presets` | String | `webp:80:1920:0`, `jpg:85:1280:0` and `avif:60:0:0` | `format:quality:longest side:enabled`, separated by `\|`. Side 0 keeps the size |
| `LauncherApps` | String | Empty | Paths of the Launcher programs, separated by `\|` |
| `RecentResults` | String | Empty | Paths of the latest results, separated by `\|` |
| `ExifToolPath` | String | Empty | Path of `exiftool.exe` chosen by hand |
| `CutoutThreshold`, `CutoutSoftness` | String | 50 | Threshold and soft edge for background removal |
| `UpdateCheckedAt`, `UpdateAnnounced` | String | Empty | Last check and last version announced |

Start with Windows also adds the `FileTools` value in `HKEY_CURRENT_USER\Software\Microsoft\Windows\CurrentVersion\Run`.

A new shortcut must include Ctrl or Alt. If another app already uses it, the previous one is kept. **Reset** goes back to the default.

The installer works in `%LOCALAPPDATA%\Programs\FileTools`, without administrator rights. Before copying it closes FileTools if it is open and, if “Start with Windows” was on, points it to the installed copy. Uninstalling removes that value but keeps the settings.

## Command line

```text
FileTools.exe --run <action> [options] <files…>
```

| Action | What it does |
|---|---|
| `to:<ext>` | Converts to that format. TAR.GZ is `to:tgz` |
| `preset:<format>:<quality>:<longest side>` | Converts like a preset, for example `preset:webp:80:1920` |
| `act:zip` | Compresses the files into a ZIP |
| `tool:compress`, `tool:metadata`, `tool:rotate` | Compress, clean metadata and rotate |
| `tool:info`, `tool:hash` | Metadata and hash |
| `tool:nobg`, `tool:background`, `tool:crop` | Remove the background, add a backdrop and crop the borders of an image |
| `tool:redact`, `tool:ocr` | Redact **without review** and extract text |
| `tool:split`, `tool:merge` | Split a PDF; merge PDFs, images or documents |
| `tool:count` | Count the words of a document or measure a folder |
| `tool:mute`, `tool:audio`, `tool:gif`, `tool:frame` | Video tools |
| `tool:normalize`, `tool:mono`, `tool:silence` | Audio tools |
| `tool:extract` | Extract an archive |

| Option | What it does |
|---|---|
| `--log <file>` | Writes the result to a UTF-8 file |
| `--defaults` | Ignores the saved settings |
| `--lang es\|en` | Language of the messages and file names |
| `--cancel-after <ms>` | Cancels the task after that time; used by the tests |

The exit code is 0 if everything went well and 1 if it failed. The first line of the log is `OK` or `ERROR`, a tab and the message. Then comes one generated file per line; `tool:info` and `tool:hash` write group, name and value separated by tabs instead.

FileTools is not a console program, so PowerShell doesn't wait for it to finish. To wait and read the exit code:

```powershell
& .\FileTools.exe --run to:webp photo.jpg | Out-Null
$LASTEXITCODE
```

Other commands open a window without going through the wheel:

| Command | Window |
|---|---|
| `--settings` | Settings |
| `--send <files…>` | Send to another device |
| `--redact <file>` | Redact with review |
| `--edit <0\|1\|2> <file>` | Editor in Settings, Annotate or Crop |
| `--panel tool:info <files…>` | Information; with `tool:hash`, hashes |
| `--preview <0\|1\|2> <option> <output.png> <file> [result]` | Draws the wheel to a PNG, for debugging |

## Send server

While the **Send** window is open, FileTools serves the files over HTTP on the local network, at an address such as `http://192.168.1.34:8765/k3j9xq2a/`.

- **Port:** 8765 or the first free one among 8766–8769 and 8780–8782. If none is free, whichever Windows assigns.
- **Key:** eight random characters, new each time. Without it the server answers 404.
- **Paths:** `/<key>/` is the page with the list, and `/<key>/<n>/<name>` downloads file number `n`, starting at 0. With `?view` it is displayed instead of downloaded; the JPG, PNG, GIF and WEBP preview uses it.
- **HTTP:** accepts GET and HEAD, and range requests to resume downloads. It handles up to 32 connections at once.
- **Security:** traffic is not encrypted. Use it on networks you trust.

The window shows when a device connects and the progress of each download. The first time, Windows may ask whether to allow network access: accept it on **private networks**. **Bluetooth…** opens the Windows wizard with the files already chosen and **Share…**, the Share panel, with Nearby sharing.

## Building

```powershell
.\build.ps1
```

| Parameter | Default | What it does |
|---|---|---|
| `-Config` | `Release` | Build configuration; also `Debug` |
| `-Arch` | `x64` | Processor: `x64`, `x86` or `arm64` |
| `-Test` | No | Runs the tests at the end |
| `-BuildDir` | `build`, or `out\build-<arch>` if it isn't x64 | Build folder |

The script uses the newest Visual Studio. It looks for CMake on the PATH, in `out\tools` and in Visual Studio, in that order, and uses the vcpkg in `VCPKG_ROOT` if it is set or Visual Studio's otherwise. The dependencies in [vcpkg.json](vcpkg.json) are built the first time, which can take several minutes, and are statically linked.

By hand, with `VCPKG_ROOT` set:

```powershell
cmake -S . -B build -A x64 -DCMAKE_TOOLCHAIN_FILE="$env:VCPKG_ROOT\scripts\buildsystems\vcpkg.cmake"
cmake --build build --config Release
```

## Tests

```powershell
python tests\check_i18n.py
python tests\run_tests.py build\Release\FileTools.exe
```

- `check_i18n.py` checks that every interface text has a translation.
- `run_tests.py` creates sample files in a temporary folder, runs FileTools with `--run --defaults` and checks what it writes. `-k <text>` picks tests by name and `-j <n>` sets how many run at once.

They only need Python 3.9 or later, without packages. The ones that use ffmpeg or OCR are skipped if those aren't available; `--require ffmpeg ocr` makes them mandatory.

`packaging\test-package.ps1` tests the portable version and installing, updating and uninstalling. It changes the settings and the installation of the computer, so it only works in GitHub Actions.

To add a text to the interface, write it in Spanish inside `T(L"…")` and add its translation in [src/i18n.cpp](src/i18n.cpp).

## Publishing a version

1. Change the version number in `CMakeLists.txt`, `vcpkg.json`, `res/FileTools.rc`, `res/FileTools.manifest` and the badge of both READMEs.
2. In `CHANGELOG.md`, add a section with the number and the date, for example `## 1.4.0 - 2026-12-31`. It will be the release text.
3. Run the tests with `.\build.ps1 -Test` and push the changes to `main`.
4. Once GitHub Actions succeeds, create and push a tag with the same number and a “v” in front, for example `v1.4.0`.
5. Review the draft release and publish it.

[GitHub Actions](.github/workflows/build.yml) builds and tests every push to `main` and every pull request, on x64, x86 and ARM64. With a tag, it also checks that it matches `CMakeLists.txt`, creates the draft release with the installers, the portable versions and `SHA256SUMS`, and generates the winget manifests with [packaging/winget.ps1](packaging/winget.ps1). Submitting them to `winget-pkgs` is a manual step.

To make the same files locally, build and run `.\packaging\package.ps1 -Arch x64`; they end up in `out\release`. It uses [Inno Setup](https://jrsoftware.org/isinfo.php) and, if it isn't on the PATH, downloads a copy to `out\tools`.

The program and the installer are signed if the repository has the `SIGNING_CERTIFICATE_BASE64` and `SIGNING_CERTIFICATE_PASSWORD` secrets.

## Icons and resources

The interface icons are [Fluent UI System Icons](https://github.com/microsoft/fluentui-system-icons). They are embedded in the executable as a reduced font, `res/icons.ttf`, and don't depend on the installed fonts. To change or add one, edit the table in [res/make-icon-font.py](res/make-icon-font.py), download the font and the JSON from [its repository](https://github.com/microsoft/fluentui-system-icons/tree/main/fonts) and rebuild the font:

```powershell
pip install fonttools
python res\make-icon-font.py FluentSystemIcons-Regular.ttf FluentSystemIcons-Regular.json
```

The app icon, `res/FileTools.ico`, and the README logo, `docs/icon.png`, are rebuilt with Windows PowerShell 5.1:

```powershell
powershell -File res\make-icon.ps1
```
