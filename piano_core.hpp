// piano_core.hpp - Core piano audio synthesis
#pragma once

#include <vector>
#include <map>
#include <memory>
#include <cmath>
#include <array>

enum class MIDIEventType {
    NoteOn,
    NoteOff,
    ControlChange,
    ProgramChange
};

struct MIDIEvent {
    uint32_t timestamp;
    MIDIEventType type;
    uint8_t note;
    uint8_t velocity;
    uint8_t channel;
};

class PianoSynthesizer {
private:
    static constexpr float SAMPLE_RATE = 44100.0f;
    static constexpr float TWO_PI = 6.28318530718f;
    
    struct Voice {
        uint8_t note;
        uint8_t velocity;
        float phase;
        float amplitude;
        float decay_rate;
        bool active;
    };
    
    std::array<Voice, 128> voices; // One voice per MIDI note
    
public:
    PianoSynthesizer() {
        for (auto& voice : voices) {
            voice.active = false;
        }
    }
    
    float midiNoteToFrequency(uint8_t note) const {
        // Formula: f = 440 * 2^((n-69)/12)
        float semitones = static_cast<float>(note) - 69.0f;
        return 440.0f * std::pow(2.0f, semitones / 12.0f);
    }
    
    void noteOn(uint8_t note, uint8_t velocity) {
        if (note < 128) {
            voices[note].note = note;
            voices[note].velocity = velocity;
            voices[note].phase = 0.0f;
            voices[note].amplitude = velocity / 127.0f;
            voices[note].decay_rate = 0.0001f;
            voices[note].active = true;
        }
    }
    
    void noteOff(uint8_t note) {
        if (note < 128) {
            voices[note].active = false;
        }
    }
    
    float synthesize() {
        float output = 0.0f;
        
        for (auto& voice : voices) {
            if (!voice.active) continue;
            
            float frequency = midiNoteToFrequency(voice.note);
            float phase_increment = frequency / SAMPLE_RATE;
            
            // Multi-oscillator synthesis
            float sine = std::sin(voice.phase * TWO_PI);
            float harmonic_2 = std::sin(voice.phase * 2.0f * TWO_PI) * 0.3f;
            float harmonic_3 = std::sin(voice.phase * 3.0f * TWO_PI) * 0.15f;
            
            float oscillator = sine + harmonic_2 + harmonic_3;
            
            // Apply envelope
            voice.amplitude *= (1.0f - voice.decay_rate);
            float sample = oscillator * voice.amplitude * 0.3f;
            
            output += sample;
            
            // Update phase
            voice.phase += phase_increment;
            if (voice.phase > 1.0f) {
                voice.phase -= 1.0f;
            }
        }
        
        // Soft clipping
        return std::max(-1.0f, std::min(1.0f, output));
    }
};

class PianoCore {
private:
    PianoSynthesizer synthesizer;
    
public:
    PianoCore() = default;
    
    void playNote(int midiNote, int velocity) {
        if (midiNote >= 0 && midiNote <= 127) {
            synthesizer.noteOn(static_cast<uint8_t>(midiNote), 
                             static_cast<uint8_t>(velocity));
        }
    }
    
    void stopNote(int midiNote) {
        if (midiNote >= 0 && midiNote <= 127) {
            synthesizer.noteOff(static_cast<uint8_t>(midiNote));
        }
    }
    
    float getAudioSample() {
        return synthesizer.synthesize();
    }
};
