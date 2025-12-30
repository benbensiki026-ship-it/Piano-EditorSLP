# Piano Editor - Architecture & Design Document

## System Overview

```
┌─────────────────────────────────────────────────────────────┐
│                    Piano Editor Application                  │
├─────────────────────────────────────────────────────────────┤
│                                                               │
│  ┌──────────────────────────────────────────────────────┐  │
│  │         Main Application Loop (C++)                   │  │
│  │  - Window Management (SFML)                           │  │
│  │  - Input Processing                                  │  │
│  │  - Rendering Pipeline                               │  │
│  └──────────────────────────────────────────────────────┘  │
│                        ↓                                     │
│  ┌────────────────────────────────────────────────────┐    │
│  │    Piano Core Module (C++ with Rust Backend)       │    │
│  │  - Key State Management                            │    │
│  │  - MIDI Event Processing                           │    │
│  │  - Voice Management                                │    │
│  │  - Audio Synthesis (Rust)                          │    │
│  └────────────────────────────────────────────────────┘    │
│                        ↓                                     │
│  ┌────────────────────────────────────────────────────┐    │
│  │     Rendering Subsystem                            │    │
│  │  - Piano Keyboard (SFML)                           │    │
│  │  - Waterfall Visualization (SFML)                  │    │
│  │  - UI Elements                                      │    │
│  └────────────────────────────────────────────────────┘    │
│                        ↓                                     │
│  ┌────────────────────────────────────────────────────┐    │
│  │     Audio Output (SFML Audio)                      │    │
│  │  - Sample Generation                               │    │
│  │  - Playback Handling                               │    │
│  └────────────────────────────────────────────────────┘    │
└─────────────────────────────────────────────────────────────┘
```

## Component Breakdown

### 1. Main Application (main.cpp)

**Responsibilities:**
- Window creation and management
- Event loop orchestration
- Input handling
- Rendering pipeline coordination
- MIDI file loading

**Key Classes:**
- `PianoEditor`: Main application class
  - Window management
  - MIDI file operations
  - Playback control
  - UI rendering

**Data Flow:**
```
Input Event → Event Handler → State Update → Render
```

### 2. Piano Core (piano_core.hpp)

**Responsibilities:**
- Audio synthesis for all 88 keys
- Voice state management
- Note triggering
- Frequency to MIDI conversion
- Envelope generation

**Key Classes:**
- `PianoSynthesizer`: Core synthesis engine
  - 128 voice polyphony (one per MIDI note)
  - Multi-oscillator synthesis
  - ADSR-like envelope

- `PianoCore`: Public interface
  - `playNote(midiNote, velocity)`
  - `stopNote(midiNote)`
  - `getAudioSample()`

**Synthesis Algorithm:**
```cpp
output = (sine + 0.3*sine2x + 0.15*sine3x) * amplitude * decay
```

### 3. Waterfall Renderer (waterfall_renderer.hpp)

**Responsibilities:**
- Real-time note visualization
- Falling note animation
- Color mapping
- Grid overlay
- Performance optimization

**Key Classes:**
- `WaterfallRenderer`: Visualization engine
  - Note tracking
  - Animation updates
  - Rendering to SFML window

**Visual Features:**
```
Key Activation → Color Assignment → Animation Update → Render
```

### 4. Rust Audio Engine (audio_engine.rs & lib.rs)

**Modules:**
- `synthesis`: Oscillator bank and waveform generation
- `envelope`: ADSR envelope implementation
- `filters`: BiQuad filter for audio shaping
- `utils`: MIDI conversion utilities

**Key Functions:**
- `AudioEngine::process_audio()`: Generate audio buffer
- `MidiParser::parse_file()`: Parse MIDI files
- `midi_note_to_frequency()`: Convert MIDI notes to Hz

## Data Structures

### MIDIEvent
```cpp
struct MIDIEvent {
    uint32_t timestamp;      // Event timing in milliseconds
    MIDIEventType type;      // Note On/Off/CC/PC
    uint8_t note;           // MIDI note number (0-127)
    uint8_t velocity;       // Note velocity (0-127)
    uint8_t channel;        // MIDI channel (0-15)
};
```

### Voice State
```cpp
struct Voice {
    uint8_t note;           // Current MIDI note
    uint8_t velocity;       // Note velocity
    float phase;            // Oscillator phase (0.0-1.0)
    float amplitude;        // Current amplitude (0.0-1.0)
    float decay_rate;       // Amplitude decay per sample
    bool active;            // Is voice playing?
};
```

## Threading Model

```
Main Thread (Rendering)
├── Input Processing
├── MIDI Playback Logic
├── Waterfall Updates
└── Rendering

Audio Thread (Synthesis) - Real-time critical
├── Oscillator Tick
├── Envelope Processing
├── Sample Output
└── Thread-safe queue to speaker
```

**Synchronization:**
- `std::mutex` protects MIDI event queue
- Lock-free data structures where possible
- Atomic flags for thread control

## Audio Pipeline

```
MIDI Input
    ↓
Event Parser (Rust)
    ↓
Voice Allocation
    ↓
Oscillator Bank
    ↓
Envelope Generator
    ↓
Filter Processing (optional)
    ↓
Soft Clipping
    ↓
Audio Output (SFML)
```

## Rendering Pipeline

```
Input Events
    ↓
Update Key Activations
    ↓
Update Waterfall Notes
    ↓
Clear Screen
    ↓
Render Waterfall Background
    ↓
Render Grid Lines
    ↓
Render Falling Notes
    ↓
Render Piano Keyboard
    ↓
Render UI Elements
    ↓
Display Frame
```

## Key Algorithms

### Frequency Calculation
```cpp
float frequency = 440.0f * pow(2.0f, (note - 69) / 12.0f)
```
- A4 (note 69) = 440 Hz
- Each semitone = 2^(1/12) ≈ 1.0595 ratio

### Waveform Generation (Sine)
```cpp
float output = sin(phase * 2π)
phase += frequency / SAMPLE_RATE
```

### ADSR Envelope
```
Attack:  0.0 → 1.0 over attack_time
Decay:   1.0 → sustain_level over decay_time
Sustain: sustain_level (held)
Release: sustain_level → 0.0 over release_time
```

### Color Mapping (HSL to RGB)
```cpp
hue = (keyIndex / 88) * 360°   // Red to Violet
saturation = 0.8f
lightness = 0.5f
```

## Performance Characteristics

### Time Complexity
- Note triggering: O(1)
- MIDI file parsing: O(n) where n = number of events
- Rendering: O(k) where k = active notes in waterfall
- Audio synthesis: O(v) where v = active voices

### Space Complexity
- Piano core: O(128) for voice states
- MIDI events: O(n) for loaded file
- Waterfall: O(k) for active notes (typically < 100)
- Screen memory: O(w*h) for framebuffer

### Optimization Techniques
1. **SIMD**: Vectorized operations (-march=native)
2. **Lock-free**: Minimal mutex usage in audio loop
3. **Pre-allocation**: Avoid dynamic allocation in hot paths
4. **Culling**: Remove off-screen waterfall notes
5. **Caching**: Frequency lookup table (optional)

## MIDI File Format Support

### Parsing Flow
```
Read Header
    ↓
Extract Format (0 or 1)
    ↓
Parse Tracks
    ↓
Extract Meta Events (Tempo, Time Sig)
    ↓
Extract Note Events
    ↓
Sort by Timestamp
    ↓
Populate Event Queue
```

### Supported Events
- Note On (0x90-0x9F)
- Note Off (0x80-0x8F)
- Control Change (0xB0-0xBF)
- Program Change (0xC0-0xCF)
- Pitch Bend (0xE0-0xEF)
- Meta Events (0xFF)

## State Management

### Key Activation States
```
0.0 = Inactive
0.0-1.0 = Decaying
1.0 = Active
```

### MIDI Playback States
```
STOPPED → PLAYING → STOPPED
         (spacebar)
```

### Waterfall Note Lifecycle
```
Created (yPos=0) → Falling → Decaying → Removed
```

## Error Handling

### MIDI File Errors
```cpp
try {
    parser.parse_file(filename);
} catch (const MIDIException& e) {
    log_error("MIDI Parse Error: " + e.message());
    return false;
}
```

### Audio Errors
- Handled gracefully with fallback to silence
- No crash on audio device unavailable
- Logged to console for debugging

### Memory Errors
- Pre-allocated fixed-size vectors
- No dynamic allocation in audio loop
- Stack-based objects where possible

## Extensibility Points

1. **Custom Synthesizers**
   - Inherit from `PianoSynthesizer`
   - Implement custom `synthesize()` method

2. **Effect Filters**
   - Add to `filters` module in Rust
   - Process samples post-synthesis

3. **MIDI Controllers**
   - Parse additional MIDI events
   - Map to synthesis parameters

4. **Visualization Effects**
   - Extend `WaterfallRenderer`
   - Add particle systems or 3D effects

## Build Configuration

### CMake Targets
- `PianoEditor`: Main executable
- `build_rust`: Rust library compilation
- Tests: Unit test targets

### Compiler Flags
```cmake
Release: -O3 -march=native
Debug:   -g -O0
```

## Dependencies Graph

```
PianoEditor
├── SFML 2.6+
│   ├── OpenGL
│   ├── X11 (Linux)
│   └── Cocoa (macOS)
├── C++ Standard Library
├── Rust std library
├── libmidifile
└── System Audio Drivers
```

## Version Information

- C++ Standard: C++17
- Rust Edition: 2021
- SFML: 2.6 or newer
- CMake: 3.16 or newer
- Audio: 44.1 kHz, 16-bit (expandable)

## Future Architecture Enhancements

1. **Plugin System**: VST/AU wrapper
2. **Streaming**: Real-time MIDI input from hardware
3. **Effects Chain**: Modular effects processing
4. **GPU Synthesis**: CUDA/OpenCL acceleration
5. **Network**: OSC support for remote control

## Testing Strategy

### Unit Tests
- Frequency calculations
- MIDI parsing
- Voice management
- Envelope generation

### Integration Tests
- MIDI file loading and playback
- Real-time synthesis
- Rendering performance

### System Tests
- End-to-end MIDI import and playback
- CPU/memory profiling
- Latency measurements

---

**Document Version**: 1.0
**Last Updated**: December 2025
**Architecture**: Hybrid C++/Rust with SFML GUI
