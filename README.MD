<h1 align="center">glyphwave</h1>

<p align="center">
  <b>Video into characters.</b>
</p>

<p align="center">
  A minimalist ASCII video player for Linux.
</p>

---

## Features

- Real-time ASCII video rendering
- Ten built-in color palettes
- Eight character sets
- True-color rendering
- Glyph density calibration
- Ordered dithering
- Edge enhancement
- CRT scanlines and vignette
- Adjustable gamma and contrast
- Background ASCII rendering
- Audio playback
- Keyboard-driven interface
- Borderless and fullscreen modes
- PNG and plain-text frame export
- Persistent configuration
- Drag and drop

## Requirements

- C++17
- Qt 6.8 or newer
- Qt Multimedia
- Qt Concurrent
- CMake 3.21 or newer
- A monospace font

## Arch Linux

```bash
sudo pacman -S --needed \
    base-devel cmake ninja \
    qt6-base qt6-multimedia \
    qt6-multimedia-ffmpeg \
    ttf-dejavu
```

## Build

```bash
cmake -S . -B build -G Ninja \
    -DCMAKE_BUILD_TYPE=Release

cmake --build build
```

## Run

```bash
./build/glyphwave video.mp4
```

## Rice mode

```bash
glyphwave \
    --theme mocha \
    --charset dense \
    --font-size 9 \
    --borderless \
    --clean \
    --loop \
    --mute \
    video.mp4
```

## Themes

- Mocha
- Tokyo Night
- Gruvbox
- Nord
- Matrix
- Amber
- Cyberpunk
- Dracula
- Monochrome
- True Color

## Configuration

User configuration is stored in:

```text
~/.config/glyphwave/glyphwave.ini
```

Press Ctrl+S to save the current settings.

## Controls

| Key | Action |
|-----|--------|
| Space | Play / Pause |
| O | Open video |
| T | Cycle themes |
| A | Cycle character sets |
| C | True color |
| G | Matrix |
| B | Monochrome |
| H | Toggle HUD |
| Tab | Clean mode |
| F | Fullscreen |
| W | Borderless |
| S | Save PNG |
| Shift+S | Export text |
| Ctrl+S | Save configuration |
| F1 | Help |
| Q | Quit |

## Command line

```bash
glyphwave --help
glyphwave --list-themes
glyphwave --list-charsets
```

## License

MIT

