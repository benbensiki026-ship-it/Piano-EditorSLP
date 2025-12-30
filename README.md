# Piano Editor - 88 Keys with MIDI Import & Waterfall Visualization

A professional-grade desktop piano editor built with C++ and Rust for high-performance real-time audio synthesis, MIDI file import, and beautiful waterfall visualization.

## Features

### 🎹 88-Key Piano Keyboard
- Full standard piano range (A0 to C8)
- Real-time visual feedback with key highlighting
- White and black key rendering
- Mouse and keyboard input support

### 🎵 MIDI Import & Playback
- Import standard MIDI files (.mid, .midi)
- Real-time MIDI event processing
- Support for Note On/Off, Control Change, and Program Change events
- Playback synchronization with visual feedback

### 💧 Waterfall Visualization
- Real-time note visualization with falling animation
- Color-coded by pitch for visual recognition
- Velocity-based glow effects
- Grid overlay for key identification
- Playhead indicator for timing reference

### 🔊 High-Performance Audio Synthesis
- Polyphonic synthesis (up to 128 simultaneous voices)
- Multi-oscillator synthesis with harmonics
- Smooth envelope generation (ADSR-like)
- Real-time audio processing using Rust backend

## Architecture

### C++ Components
- **main.cpp**: Main application loop and window management
- **piano_core.hpp**: Audio synthesis engine
- **waterfall_renderer.hpp**: Real-time visualization

### Rust Components
- **audio_engine.rs**: High-performance audio synthesis and MIDI parsing
- **Optimized for real-time performance**

### Dependencies
- **SFML 2.6+**: Graphics and audio rendering
- **Rust toolchain**: For audio engine compilation
- **libmidifile**: MIDI file parsing

## Building

### Prerequisites
```bash
# Ubuntu/Debian
sudo apt-get install libsfml-dev cmake build-essential

# macOS
brew install sfml cmake

# Windows
# Download SFML binaries from https://www.sfml-dev.org/
```

### Compile Rust and C++ Components
```bash
mkdir build
cd build
cmake ..
cmake --build . --config Release
```

### Run
```bash
./bin/PianoEditor
# Or with MIDI file:
./bin/PianoEditor path/to/file.mid
```

## Controls

### Keyboard Shortcuts
| Key | Action |
|-----|--------|
| Mouse Click | Play note |
| Spacebar | Play/Stop MIDI |
| O | Open MIDI file |
| W | Toggle Waterfall display |
| Esc | Exit |

### Mouse
- Click on piano keys to play notes
- Keys highlight on activation
- Visual feedback for all interactions

## Performance Optimizations

### C++ Optimizations
- SIMD vectorization (-march=native)
- Lock-free data structures for audio thread
- Pre-allocated buffers to avoid heap fragmentation
- Efficient key state management

### Rust Optimizations
- Custom allocator tuning
- SIMD-accelerated synthesis
- Lock-free synchronization primitives
- Compile-time optimizations (LTO)

## MIDI File Support

### Supported Format
- Standard MIDI Files (SMF) Format 0 and 1
- Time Division: Ticks Per Quarter Note (TPQN)
- Meta Events: Tempo, Time Signature, Track Name
- Channel Messages: Note On/Off, Control Change, Program Change

### Limitations
- Maximum 100,000 events per file
- MIDI notes 0-127 (full range)
- Single tempo for simplicity (can be extended)

## Audio Synthesis Details

### Oscillator Design
```
Output = (Sine + 0.3*Sine2x + 0.15*Sine3x) * Amplitude * Envelope
```

### Frequency Calculation
```
Frequency(note) = 440 * 2^((note - 69) / 12)
Note 69 = A4 = 440 Hz
```

### Envelope
- Attack: Instant
- Decay: -0.0001 per sample
- Sustain: Held at current level
- Release: Immediate on note off

## Waterfall Visualization

### Visual Features
- **Colors**: Spectrum mapping from bass (red) to treble (violet)
- **Height**: 15 pixels per note
- **Speed**: Adjustable fall speed (default 2.0)
- **Decay**: Exponential fade out (0.98x per frame)

### Performance
- GPU-accelerated rendering with SFML
- Efficient vertex buffer updates
- Culling of off-screen notes

## Advanced Usage

### Loading MIDI Files Programmatically
```cpp
PianoEditor editor;
editor.loadMIDIFile("path/to/song.mid");
editor.playMIDI();
```

### Audio Access
```cpp
// Get audio sample for custom processing
float sample = editor.pianoCore.getAudioSample();
```

### Custom Colors
```cpp
// Modify in waterfall_renderer.hpp
keyColors[i] = sf::Color(r, g, b);
```

## Troubleshooting

### Audio Not Working
1. Check SFML audio device availability
2. Ensure audio drivers are installed
3. Try different audio backends on Linux

### MIDI Not Playing
1. Verify MIDI file format (should be valid SMF)
2. Check console for parsing errors
3. Ensure MIDI notes are in valid range (0-127)

### Performance Issues
- Close other applications
- Enable V-Sync if dropping frames
- Reduce waterfall effect complexity
- Check for message box dialogs

## Future Enhancements

- [ ] Recording MIDI output
- [ ] Adjustable synthesizer parameters (filter, LFO)
- [ ] Multiple instruments/sounds
- [ ] Sustain pedal simulation
- [ ] MIDI export functionality
- [ ] Themes and customization
- [ ] Linux VST plugin version
- [ ] Touch screen support
- [ ] Real-time note analysis/visualization

## Technical Details

### Thread Safety
- Mutex-protected MIDI event queue
- Lock-free audio synthesis thread
- Safe concurrent access to key states

### Real-Time Performance
- 60 FPS render target
- 44.1 kHz audio synthesis
- Sub-millisecond latency on capable hardware

### Memory Management
- Pre-allocated structures (no runtime allocation in audio loop)
- Efficient deque for waterfall notes
- RAII for automatic resource cleanup

## License

This project is provided as-is for educational and personal use.

## Contributing

Contributions welcome! Areas of interest:
- Performance optimizations
- Additional synthesis algorithms
- Extended MIDI support
- UI improvements
- Platform-specific features

## Author

Created as a professional-grade piano editor combining the performance of C++ with the safety and ergonomics of Rust.

---

For issues, feature requests, or documentation improvements, please refer to the inline code comments and architecture documentation.
