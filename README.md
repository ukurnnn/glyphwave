<p align="center">
  <img src=".github/assets/banner.svg" alt="glyphwave — video into characters" width="100%">
</p>

<p align="center">
  <b>A minimalist, real-time ASCII video player for Linux and Windows.</b><br>
  Drop in any video and watch it re-drawn in text, with ten palettes, eight glyph sets and a CRT glow.
</p>

<p align="center">
  <a href="https://github.com/ukurnnn/glyphwave/actions/workflows/build.yml"><img src="https://img.shields.io/github/actions/workflow/status/ukurnnn/glyphwave/build.yml?branch=main&style=for-the-badge&label=build&labelColor=11111b&color=a6e3a1" alt="Build"></a>
  <img src="https://img.shields.io/badge/C%2B%2B-17-89b4fa?style=for-the-badge&logo=cplusplus&logoColor=white&labelColor=11111b" alt="C++17">
  <img src="https://img.shields.io/badge/Qt-6.8%2B-a6e3a1?style=for-the-badge&logo=qt&logoColor=white&labelColor=11111b" alt="Qt 6.8+">
  <img src="https://img.shields.io/badge/platform-Linux-f9e2af?style=for-the-badge&logo=linux&logoColor=white&labelColor=11111b" alt="Linux">
  <a href="LICENSE"><img src="https://img.shields.io/github/license/ukurnnn/glyphwave?style=for-the-badge&labelColor=11111b&color=cba6f7" alt="MIT License"></a>
  <a href="https://github.com/ukurnnn/glyphwave/stargazers"><img src="https://img.shields.io/github/stars/ukurnnn/glyphwave?style=for-the-badge&labelColor=11111b&color=f5c2e7" alt="Stars"></a>
</p>

<p align="center">
  <a href="#-features">Features</a> •
  <a href="#-install">Install</a> •
  <a href="#-usage">Usage</a> •
  <a href="#-controls">Controls</a> •
  <a href="#-themes--charsets">Themes</a> •
  <a href="#%EF%B8%8F-configuration">Config</a>
</p>

---

<!--
  📸 Add a demo here. It is the single biggest upgrade for this README.
  Record ~5 s with `wf-recorder` or `peek`, convert it to GIF/WebP, save it as
  .github/assets/demo.gif and uncomment the line below.
-->
<!-- <p align="center"><img src=".github/assets/demo.gif" alt="glyphwave demo" width="90%"></p> -->

## ✨ Features

<table>
<tr>
<td width="50%" valign="top">

**🎞 Rendering**
- Real-time ASCII video rendering
- True-color mode, or 10 hand-tuned palettes
- 8 character sets, with glyph-density calibration
- Ordered dithering and edge enhancement
- Adjustable gamma, contrast and brightness
- Rendering runs off the UI thread

</td>
<td width="50%" valign="top">

**📺 Experience**
- CRT scanlines and vignette
- Audio playback
- Keyboard-driven interface
- Borderless, fullscreen and clean modes
- Export frames to PNG or plain text
- Drag and drop, with settings saved between runs

</td>
</tr>
</table>

## 📦 Install

### Windows

Grab **[glyphwave-setup-x64.exe](https://github.com/ukurnnn/glyphwave/releases/latest/download/glyphwave-setup-x64.exe)** from the [latest release](https://github.com/ukurnnn/glyphwave/releases/latest) and run it — no admin rights needed. Adds a Start menu entry and *Open with → glyphwave* for videos.

Prefer no install? Use **[glyphwave-windows-x64-portable.zip](https://github.com/ukurnnn/glyphwave/releases/latest/download/glyphwave-windows-x64-portable.zip)**: unzip anywhere, run `glyphwave.exe`.

> The exe isn't code-signed, so SmartScreen may warn on first launch → *More info* → *Run anyway*.

### Any Linux distro (AppImage)

```bash
wget https://github.com/ukurnnn/glyphwave/releases/latest/download/glyphwave-x86_64.AppImage
chmod +x glyphwave-x86_64.AppImage
./glyphwave-x86_64.AppImage video.mp4
```

Bundles Qt and FFmpeg, runs natively on Wayland and X11. Needs `libfuse2` (or run with `--appimage-extract-and-run`).

### Arch Linux (PKGBUILD)

Recommended on Arch Linux. Build locally from the PKGBUILD; this tracks the current Git version.

Make sure Arch is fully up to date and install the build tools first:

```bash
sudo pacman -Syu --needed base-devel git
git clone https://github.com/ukurnnn/glyphwave.git
cd glyphwave/packaging
makepkg -si
```

### Arch Linux (binary repo)

**Optional: unsigned third-party repository.** Prebuilt packages are published by CI on every push. Packages are not GPG-signed yet; `SigLevel = Optional TrustAll` permits unsigned packages and repository databases and relaxes signature trust requirements for this repository. Only enable it if you trust the publisher and its build infrastructure.

Add the following section to `/etc/pacman.conf` once (edit the existing section if present):

```ini
[glyphwave]
SigLevel = Optional TrustAll
Server = https://github.com/ukurnnn/glyphwave/releases/download/repo
```

Then install glyphwave while performing a full system upgrade:

```bash
sudo pacman -Syu glyphwave-git
```

Updates then arrive with your regular `sudo pacman -Syu`. Arch does not support [partial upgrades](https://wiki.archlinux.org/title/System_maintenance#Partial_upgrades_are_unsupported).

### Build from source

<details open>
<summary><b>Dependencies</b></summary>

| Requirement | Version |
|---|---|
| C++ compiler | C++17 |
| CMake | 3.21+ |
| Qt | 6.8+ (`Widgets`, `Multimedia`, `Concurrent`) |
| Qt Multimedia backend | FFmpeg |
| Font | any monospace (DejaVu Sans Mono by default) |

On Arch Linux:

```bash
sudo pacman -S --needed base-devel cmake ninja \
    qt6-base qt6-multimedia qt6-multimedia-ffmpeg ttf-dejavu
```

</details>

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
sudo cmake --install build   # optional: installs the binary, .desktop entry and default config
```

## 🚀 Usage

```bash
glyphwave video.mp4
```

### 🍚 Rice mode

A clean, borderless, looping, muted loop: drop it on a workspace and it works as a live wallpaper.

```bash
glyphwave --theme mocha --charset dense --font-size 9 \
          --borderless --clean --loop --mute video.mp4
```

### Command-line options

<details>
<summary>Show all flags</summary>

| Flag | Description |
|---|---|
| `-t, --theme <name>` | Color theme |
| `-a, --charset <name>` | Character set |
| `--font <family>` | Monospace font family |
| `-s, --font-size <px>` | Font size in pixels |
| `--fps <n>` | Maximum render FPS |
| `--volume <0-100>` | Audio volume |
| `--gamma <n>` / `--contrast <n>` / `--brightness <n>` | Image tuning |
| `--edges <n>` / `--dither <n>` | Edge enhancement / dithering amount |
| `--scanlines <n>` / `--vignette <n>` | CRT effects |
| `--size <WxH>` | Initial window size |
| `-f, --fullscreen` | Start fullscreen |
| `-b, --borderless` | Disable window decorations |
| `-m, --mute` | Start muted |
| `-l, --loop` / `--no-loop` | Loop playback on or off |
| `--hud` | Show the information overlay |
| `--clean` | Hide the HUD and notifications |
| `--invert` | Invert brightness |
| `--fast` | Nearest-neighbor downscaling |
| `--no-sort` | Keep the original character order |
| `--no-config` | Ignore the user config |
| `--list-themes` / `--list-charsets` | List what is available |

</details>

## ⌨️ Controls

| Key | Action | | Key | Action |
|:---:|---|---|:---:|---|
| <kbd>Space</kbd> | Play / pause | | <kbd>H</kbd> | Toggle HUD |
| <kbd>O</kbd> | Open video | | <kbd>Tab</kbd> | Clean mode |
| <kbd>T</kbd> | Cycle themes | | <kbd>F</kbd> | Fullscreen |
| <kbd>A</kbd> | Cycle character sets | | <kbd>W</kbd> | Borderless |
| <kbd>C</kbd> | True color | | <kbd>S</kbd> | Save PNG |
| <kbd>G</kbd> | Matrix | | <kbd>Shift</kbd>+<kbd>S</kbd> | Export text |
| <kbd>B</kbd> | Monochrome | | <kbd>Ctrl</kbd>+<kbd>S</kbd> | Save configuration |
| <kbd>F1</kbd> | Help | | <kbd>Q</kbd> | Quit |

## 🎨 Themes & charsets

**Themes:** `mocha` · `tokyo` · `gruvbox` · `nord` · `matrix` · `amber` · `cyberpunk` · `dracula` · `mono` · `truecolor`

**Charsets:**

| Name | Ramp |
|---|---|
| `classic` | `` .'`^",:;Il!i~+_-?][}{1)(\|\/tfjrxnuvczXYUJCLQ0OZmwqpdbkhao*#MW&8%B@$`` |
| `minimal` | ` .:-=+*#%@` |
| `blocks` | ` ░▒▓█` |
| `binary` | ` 01` |
| `matrix` | ` .:;/\|!+i1z3x7v0Z8#@$` |
| `dots` | ` .·:•oO●` |
| `technical` | ` .:-=+><[]{}\|/\xX#%@$` |
| `dense` | 92-glyph ramp for maximum detail |

## ⚙️ Configuration

User config lives at `~/.config/glyphwave/glyphwave.ini`. Press <kbd>Ctrl</kbd>+<kbd>S</kbd> in the player to save the current settings there.

<details>
<summary>Default <code>glyphwave.ini</code></summary>

```ini
[appearance]
theme=mocha          ; mocha, tokyo, gruvbox, nord, matrix, amber, cyberpunk, dracula, mono, truecolor
charset=classic      ; classic, minimal, blocks, binary, matrix, dots, technical, dense
font=DejaVu Sans Mono
font_size=10
sort_glyphs=true     ; sort characters by measured glyph density

[playback]
fps=60
volume=65
loop=true

[image]
gamma=1.10           ; 0.2 – 3.0
contrast=1.15        ; 0.1 – 3.0
brightness=0.00      ; -1.0 – 1.0
edges=0.30           ; 0.0 – 2.0
dither=0.12          ; 0.0 – 1.0
scanlines=0.00       ; 0.0 – 0.8
vignette=0.12        ; 0.0 – 0.9
inverted=false
smooth=true          ; high-quality downscaling

[window]
hud=false
borderless=false
clean=false
```

</details>

## 🗂 Project layout

```text
glyphwave/
├── src/
│   ├── main.cpp        # window, playback, input, config, CLI
│   ├── renderer.hpp    # frame → glyph grid (dither, edges, CRT effects)
│   └── themes.hpp      # palettes and character sets
├── config/glyphwave.ini
├── packaging/          # PKGBUILD + .desktop entry
└── CMakeLists.txt
```

## 🤝 Contributing

Issues and PRs are welcome. New palettes and charsets are the easiest place to start: they are plain data in `src/themes.hpp`.

## 📄 License

[MIT](LICENSE) © ukurnnn

<p align="center"><sub><code>.:-=+*#%@</code> made with characters <code>@%#*+=-:.</code></sub></p>
