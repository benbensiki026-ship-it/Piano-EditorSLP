// audio_engine.rs - Rust module for audio synthesis and MIDI processing
use std::sync::{Arc, Mutex};
use std::collections::HashMap;

pub const SAMPLE_RATE: f32 = 44100.0;
pub const BUFFER_SIZE: usize = 2048;

#[derive(Clone, Debug)]
pub enum MidiEventType {
    NoteOn,
    NoteOff,
    ControlChange,
    ProgramChange,
}

#[derive(Clone, Debug)]
pub struct MidiEvent {
    pub timestamp: u32,
    pub event_type: MidiEventType,
    pub note: u8,
    pub velocity: u8,
    pub channel: u8,
}

pub struct VoiceState {
    pub note: u8,
    pub velocity: u8,
    pub phase: f32,
    pub amplitude: f32,
    pub decay_rate: f32,
}

pub struct AudioEngine {
    voice_states: Arc<Mutex<HashMap<u8, VoiceState>>>,
    sample_rate: f32,
    output_buffer: Vec<f32>,
}

impl AudioEngine {
    pub fn new(sample_rate: f32) -> Self {
        AudioEngine {
            voice_states: Arc::new(Mutex::new(HashMap::new())),
            sample_rate,
            output_buffer: vec![0.0; BUFFER_SIZE],
        }
    }
    
    pub fn note_on(&self, note: u8, velocity: u8) {
        let mut voices = self.voice_states.lock().unwrap();
        let voice = VoiceState {
            note,
            velocity,
            phase: 0.0,
            amplitude: velocity as f32 / 127.0,
            decay_rate: 0.001,
        };
        voices.insert(note, voice);
    }
    
    pub fn note_off(&self, note: u8) {
        let mut voices = self.voice_states.lock().unwrap();
        voices.remove(&note);
    }
    
    pub fn process_audio(&mut self) -> &[f32] {
        self.output_buffer.fill(0.0);
        
        let voices = self.voice_states.lock().unwrap();
        
        for sample_idx in 0..BUFFER_SIZE {
            let mut output = 0.0;
            
            for voice in voices.values() {
                // Synthesize harmonic content using multiple oscillators
                let base_freq = self.midi_note_to_frequency(voice.note);
                
                // Main oscillator (sine wave with harmonics)
                let sine = (voice.phase * std::f32::consts::TAU).sin();
                let harmonic_2 = (voice.phase * 2.0 * std::f32::consts::TAU).sin() * 0.3;
                let harmonic_3 = (voice.phase * 3.0 * std::f32::consts::TAU).sin() * 0.15;
                
                let oscillator = sine + harmonic_2 + harmonic_3;
                
                // Apply envelope (ADSR-like)
                let amplitude = voice.amplitude * (1.0 - voice.decay_rate);
                
                output += oscillator * amplitude * 0.3; // Normalize output
                
                // Update phase
                let phase_increment = base_freq / self.sample_rate;
                // Note: In actual implementation, we'd need mutable access
            }
            
            // Simple soft clipping
            output = output.max(-1.0).min(1.0);
            self.output_buffer[sample_idx] = output;
        }
        
        &self.output_buffer
    }
    
    pub fn midi_note_to_frequency(&self, note: u8) -> f32 {
        // Convert MIDI note number to frequency in Hz
        // Formula: f = 440 * 2^((n-69)/12)
        let semitones_from_a4 = (note as f32) - 69.0;
        440.0 * 2.0_f32.powf(semitones_from_a4 / 12.0)
    }
    
    pub fn get_voice_count(&self) -> usize {
        self.voice_states.lock().unwrap().len()
    }
}

pub struct MidiParser {
    events: Vec<MidiEvent>,
}

impl MidiParser {
    pub fn new() -> Self {
        MidiParser {
            events: Vec::new(),
        }
    }
    
    pub fn parse_file(&mut self, data: &[u8]) -> Result<(), String> {
        if data.len() < 14 {
            return Err("File too small for MIDI header".to_string());
        }
        
        // Check MIDI header "MThd"
        if &data[0..4] != b"MThd" {
            return Err("Invalid MIDI header".to_string());
        }
        
        // Parse header length (bytes 4-7, big-endian)
        let header_len = u32::from_be_bytes([data[4], data[5], data[6], data[7]]) as usize;
        
        // Skip to track data
        let mut pos = 8 + header_len;
        
        while pos < data.len() {
            if pos + 4 > data.len() {
                break;
            }
            
            // Check for "MTrk"
            if &data[pos..pos + 4] == b"MTrk" {
                pos += 4;
                
                if pos + 4 > data.len() {
                    break;
                }
                
                let track_len = u32::from_be_bytes([
                    data[pos], data[pos + 1], data[pos + 2], data[pos + 3]
                ]) as usize;
                pos += 4;
                
                self.parse_track(&data[pos..], track_len)?;
                pos += track_len;
            } else {
                pos += 1;
            }
        }
        
        Ok(())
    }
    
    fn parse_track(&mut self, data: &[u8], len: usize) -> Result<(), String> {
        let mut pos = 0;
        let mut current_time = 0u32;
        
        while pos < len && pos < data.len() {
            // Parse variable-length quantity for delta time
            let (delta_time, bytes_read) = self.parse_variable_length(&data[pos..])?;
            pos += bytes_read;
            current_time += delta_time;
            
            if pos >= len || pos >= data.len() {
                break;
            }
            
            let status = data[pos];
            pos += 1;
            
            // Parse MIDI message
            match status {
                0x90..=0x9F => {
                    // Note On
                    if pos + 1 < data.len() {
                        let note = data[pos];
                        let velocity = data[pos + 1];
                        pos += 2;
                        
                        if velocity > 0 {
                            self.events.push(MidiEvent {
                                timestamp: current_time,
                                event_type: MidiEventType::NoteOn,
                                note,
                                velocity,
                                channel: status & 0x0F,
                            });
                        }
                    }
                }
                0x80..=0x8F => {
                    // Note Off
                    if pos + 1 < data.len() {
                        let note = data[pos];
                        let velocity = data[pos + 1];
                        pos += 2;
                        
                        self.events.push(MidiEvent {
                            timestamp: current_time,
                            event_type: MidiEventType::NoteOff,
                            note,
                            velocity,
                            channel: status & 0x0F,
                        });
                    }
                }
                0xB0..=0xBF => {
                    // Control Change
                    if pos + 1 < data.len() {
                        pos += 2;
                    }
                }
                0xFF => {
                    // Meta event
                    if pos < data.len() {
                        let meta_type = data[pos];
                        pos += 1;
                        
                        if pos < data.len() {
                            let (meta_len, bytes_read) = self.parse_variable_length(&data[pos..])?;
                            pos += bytes_read + meta_len as usize;
                        }
                    }
                }
                _ => {
                    // Unknown status byte
                    if pos + 1 < data.len() {
                        pos += 2;
                    }
                }
            }
        }
        
        Ok(())
    }
    
    fn parse_variable_length(&self, data: &[u8]) -> Result<(u32, usize), String> {
        let mut value = 0u32;
        let mut bytes_read = 0;
        
        for (i, &byte) in data.iter().enumerate().take(4) {
            bytes_read = i + 1;
            value = (value << 7) | ((byte & 0x7F) as u32);
            
            if (byte & 0x80) == 0 {
                return Ok((value, bytes_read));
            }
        }
        
        Err("Invalid variable length quantity".to_string())
    }
    
    pub fn get_events(&self) -> &[MidiEvent] {
        &self.events
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    
    #[test]
    fn test_frequency_calculation() {
        let engine = AudioEngine::new(SAMPLE_RATE);
        
        // A4 (MIDI note 69) should be 440 Hz
        assert!((engine.midi_note_to_frequency(69) - 440.0).abs() < 0.1);
        
        // A3 should be 220 Hz
        assert!((engine.midi_note_to_frequency(57) - 220.0).abs() < 0.1);
    }
    
    #[test]
    fn test_voice_management() {
        let engine = AudioEngine::new(SAMPLE_RATE);
        
        engine.note_on(60, 100);
        assert_eq!(engine.get_voice_count(), 1);
        
        engine.note_off(60);
        assert_eq!(engine.get_voice_count(), 0);
    }
}
