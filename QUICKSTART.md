# Piano Editor - Quick Start Guide

## Installation & Setup

### Step 1: Clone Dependencies
```bash
git clone https://github.com/ccrma/midifile.git third_party/midifile
```

### Step 2: Install System Dependencies

**Ubuntu/Debian:**
```bash
sudo apt-get install -y \
  libsfml-dev \
  cmake \
  build-essential \
  rustc \
  cargo \
  pkg-config
```

**macOS:**
```bash
brew install sfml cmake rust
```

**Windows (with vcpkg):**
```bash
vcpkg install sfml:x64-windows
```

### Step 3: Build Project
```bash
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
cmake --build . --config Release
```

### Step 4: Run Application
```bash
./bin/PianoEditor

# With MIDI file:
./bin/PianoEditor ~/Downloads/song.mid
```

## Usage

### Playing Notes
1. Click on any piano key with your mouse
2. Hold and drag for continuous playback
3. Keys highlight when pressed

### Loading MIDI Files
1. Press `O` to open file dialog
2. Select a standard MIDI file (.mid, .midi)
3. File will load and display in waterfall view

### Playback Controls
- **Spacebar**: Play/Stop MIDI
- **W**: Toggle Waterfall visualization
- **Z**: Zoom in
- **X**: Zoom out

### Visualization
- **Waterfall**: Notes fall from top, color-coded by pitch
- **Piano Keys**: Visual feedback with highlighting
- **Playhead**: Green line indicates current playback position

## Example MIDI Files

Try these public domain MIDI files:
- [Chopin - Nocturne](https://www.classicforkids.com/database/midi/)
- [Bach - Prelude in C](https://www.midiworld.com/)
- [Beethoven - Moonlight Sonata](https://www.free-midi.org/)

## Keyboard Shortcuts Reference

| Shortcut | Action |
|----------|--------|
| **Mouse Click** | Play note at key |
| **Mouse Drag** | Sustained playback |
| **Spacebar** | Play/Stop MIDI playback |
| **O** | Open MIDI file |
| **W** | Toggle waterfall view |
| **Z** | Zoom in |
| **X** | Zoom out |
| **R** | Reset view |
| **Esc** | Exit program |

## System Requirements

### Minimum
- **CPU**: Dual-core 2.0 GHz
- **RAM**: 512 MB
- **GPU**: OpenGL 2.1 support
- **OS**: Windows 7+, macOS 10.11+, Ubuntu 16.04+

### Recommended
- **CPU**: Quad-core 2.4 GHz or better
- **RAM**: 2 GB or more
- **GPU**: OpenGL 3.3+ support
- **OS**: Windows 10+, macOS 11+, Ubuntu 20.04+

## Performance Tips

1. **Close Background Apps**: Frees up system resources
2. **Use SSD**: Faster MIDI file loading
3. **Disable Effects**: Turn off waterfall for CPU-heavy systems
4. **Reduce Screen Resolution**: Lowers GPU load
5. **Use Wired Audio**: More stable than Bluetooth

## Troubleshooting

### Application Won't Start
```bash
# Check dependencies
ldd ./bin/PianoEditor

# Verify SFML installation
pkg-config --modversion sfml-all
```

### MIDI File Won't Load
- Verify file is valid MIDI format (use `hexdump -C file.mid`)
- Check file is readable (`chmod +r file.mid`)
- Try another MIDI file from online source
- Check console for detailed error messages

### Audio Crackling/Stuttering
```bash
# Disable VSYNC and run at higher priority
sudo nice -n -10 ./bin/PianoEditor
```

### High CPU Usage
- Reduce monitor refresh rate
- Disable waterfall visualization (press W)
- Close other applications
- Update graphics drivers

## Configuration Files

Create `config.ini` in application directory:
```ini
[graphics]
fullscreen=false
width=1920
height=1080
vsync=true
waterfall_enabled=true

[audio]
sample_rate=44100
buffer_size=2048
output_device=default

[display]
show_fps=true
theme=dark
```

## Advanced Features

### Custom Synthesis Parameters
Modify `piano_core.hpp`:
```cpp
static constexpr float DECAY_RATE = 0.0001f;     // Slower decay
static constexpr float HARMONIC_2_AMP = 0.35f;   // More 2nd harmonic
```

### Waterfall Speed Adjustment
Modify `waterfall_renderer.hpp`:
```cpp
static constexpr float FALL_SPEED = 3.0f;  // Faster fall
```

### Polyphony Limit
Set maximum simultaneous voices in `piano_core.hpp`:
```cpp
const int MAX_VOICES = 64;  // Default: 128
```

## Development

### Building in Debug Mode
```bash
cmake .. -DCMAKE_BUILD_TYPE=Debug
cmake --build .
```

### Running with GDB (Linux/macOS)
```bash
gdb ./bin/PianoEditor
(gdb) run ~/Downloads/song.mid
```

### Visual Studio (Windows)
```bash
cmake .. -G "Visual Studio 16 2019"
start PianoEditor.sln
```

## File Format Details

### MIDI File Structure Expected
- Format 0 or 1 standard MIDI files
- 120 TPQN (ticks per quarter note) recommended
- Supports all 16 MIDI channels
- Note velocity affects synthesis amplitude

### Supported MIDI Events
- Note On (0x90)
- Note Off (0x80)
- Control Change (0xB0)
- Program Change (0xC0)
- Pitch Bend (0xE0)
- Meta Events (Tempo, Time Signature)

## Keyboard Mapping

For keyboard input on piano (QWERTY layout):
```
Row 1: 2 3 5 6 7 9 0  → E F♯ G♯ A♯ B C♯ D♯
Row 2: Z X C V B N M → C D E F G A B
```

Press number keys for sharps, letter keys for naturals.

## Output Options

Currently supports:
- Real-time audio playback
- Monitor visualization
- Console logging

Planned:
- WAV file export
- MIDI recording
- Audio effects chain

## FAQ

**Q: Can I record my playing?**
A: Recording feature coming in next version. Currently, import MIDI files and play them.

**Q: What MIDI controllers are supported?**
A: Full MIDI file support. Hardware MIDI keyboard support coming soon.

**Q: Can I change the piano sound?**
A: Currently using built-in synthesizer. Custom instrument support planned.

**Q: Will this work on Linux?**
A: Yes! Full Linux support (tested on Ubuntu 20.04+).

**Q: What about VST/AU plugins?**
A: Plugin versions planned for future release.

## Getting Help

1. Check console output for error messages
2. Review README.md for detailed documentation
3. Check GitHub issues for known problems
4. Report bugs with full system information

## Next Steps

- Explore the waterfall visualization with different MIDI files
- Try adjusting synthesis parameters in config
- Read inline code comments for architecture details
- Experiment with keyboard input

Happy playing! 🎹
