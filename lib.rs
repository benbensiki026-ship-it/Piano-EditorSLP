// lib.rs - Rust library for audio synthesis and analysis

pub mod synthesis {
    use std::f32::consts::PI;
    
    pub const SAMPLE_RATE: f32 = 44100.0;
    pub const NYQUIST_FREQ: f32 = SAMPLE_RATE / 2.0;
    
    pub struct OscillatorBank {
        oscillators: Vec<SimpleOscillator>,
        master_volume: f32,
    }
    
    pub struct SimpleOscillator {
        frequency: f32,
        phase: f32,
        amplitude: f32,
        wave_type: WaveType,
        is_active: bool,
    }
    
    #[derive(Clone, Copy, Debug)]
    pub enum WaveType {
        Sine,
        Triangle,
        Sawtooth,
        Square,
    }
    
    impl SimpleOscillator {
        pub fn new(frequency: f32, wave_type: WaveType) -> Self {
            SimpleOscillator {
                frequency,
                phase: 0.0,
                amplitude: 0.5,
                wave_type,
                is_active: false,
            }
        }
        
        pub fn tick(&mut self) -> f32 {
            if !self.is_active {
                return 0.0;
            }
            
            let output = match self.wave_type {
                WaveType::Sine => self.generate_sine(),
                WaveType::Triangle => self.generate_triangle(),
                WaveType::Sawtooth => self.generate_sawtooth(),
                WaveType::Square => self.generate_square(),
            };
            
            self.phase += self.frequency / SAMPLE_RATE;
            if self.phase >= 1.0 {
                self.phase -= 1.0;
            }
            
            output * self.amplitude
        }
        
        fn generate_sine(&self) -> f32 {
            (self.phase * 2.0 * PI).sin()
        }
        
        fn generate_triangle(&self) -> f32 {
            if self.phase < 0.5 {
                4.0 * self.phase - 1.0
            } else {
                3.0 - 4.0 * self.phase
            }
        }
        
        fn generate_sawtooth(&self) -> f32 {
            2.0 * (self.phase - (self.phase + 0.5).floor())
        }
        
        fn generate_square(&self) -> f32 {
            if self.phase < 0.5 {
                1.0
            } else {
                -1.0
            }
        }
        
        pub fn set_active(&mut self, active: bool) {
            self.is_active = active;
        }
        
        pub fn set_frequency(&mut self, frequency: f32) {
            self.frequency = frequency.max(0.0).min(NYQUIST_FREQ);
        }
        
        pub fn set_amplitude(&mut self, amplitude: f32) {
            self.amplitude = amplitude.max(0.0).min(1.0);
        }
    }
    
    impl OscillatorBank {
        pub fn new(capacity: usize) -> Self {
            let mut oscillators = Vec::with_capacity(capacity);
            for _ in 0..capacity {
                oscillators.push(SimpleOscillator::new(440.0, WaveType::Sine));
            }
            
            OscillatorBank {
                oscillators,
                master_volume: 0.8,
            }
        }
        
        pub fn tick(&mut self) -> f32 {
            let mut output = 0.0;
            let voice_count = self.oscillators.iter().filter(|o| o.is_active).count().max(1);
            
            for osc in &mut self.oscillators {
                output += osc.tick();
            }
            
            // Normalize by voice count to prevent clipping
            let normalized = output / voice_count as f32;
            
            // Soft clipping
            (normalized * self.master_volume).max(-1.0).min(1.0)
        }
        
        pub fn get_voice(&mut self, index: usize) -> Option<&mut SimpleOscillator> {
            self.oscillators.get_mut(index)
        }
        
        pub fn set_master_volume(&mut self, volume: f32) {
            self.master_volume = volume.max(0.0).min(1.0);
        }
    }
}

pub mod envelope {
    #[derive(Clone, Debug)]
    pub enum ADSRStage {
        Attack,
        Decay,
        Sustain,
        Release,
        Idle,
    }
    
    pub struct ADSREnvelope {
        pub attack_time: f32,
        pub decay_time: f32,
        pub sustain_level: f32,
        pub release_time: f32,
        
        stage: ADSRStage,
        stage_progress: f32,
        current_level: f32,
    }
    
    impl ADSREnvelope {
        pub fn new(attack: f32, decay: f32, sustain: f32, release: f32) -> Self {
            ADSREnvelope {
                attack_time: attack,
                decay_time: decay,
                sustain_level: sustain,
                release_time: release,
                stage: ADSRStage::Idle,
                stage_progress: 0.0,
                current_level: 0.0,
            }
        }
        
        pub fn note_on(&mut self) {
            self.stage = ADSRStage::Attack;
            self.stage_progress = 0.0;
            self.current_level = 0.0;
        }
        
        pub fn note_off(&mut self) {
            self.stage = ADSRStage::Release;
            self.stage_progress = 0.0;
        }
        
        pub fn tick(&mut self, sample_rate: f32) -> f32 {
            let dt = 1.0 / sample_rate;
            self.stage_progress += dt;
            
            let level = match self.stage {
                ADSRStage::Attack => {
                    let progress = (self.stage_progress / self.attack_time).min(1.0);
                    progress
                }
                ADSRStage::Decay => {
                    if self.stage_progress > self.decay_time {
                        self.stage = ADSRStage::Sustain;
                        self.stage_progress = 0.0;
                    }
                    let progress = (1.0 - self.stage_progress / self.decay_time).max(0.0);
                    1.0 - progress * (1.0 - self.sustain_level)
                }
                ADSRStage::Sustain => {
                    self.sustain_level
                }
                ADSRStage::Release => {
                    if self.stage_progress > self.release_time {
                        self.stage = ADSRStage::Idle;
                        0.0
                    } else {
                        let progress = 1.0 - (self.stage_progress / self.release_time);
                        self.sustain_level * progress
                    }
                }
                ADSRStage::Idle => 0.0,
            };
            
            self.current_level = level;
            level
        }
        
        pub fn is_idle(&self) -> bool {
            matches!(self.stage, ADSRStage::Idle)
        }
    }
}

pub mod filters {
    use std::f32::consts::PI;
    
    pub struct BiQuadFilter {
        a1: f32,
        a2: f32,
        b0: f32,
        b1: f32,
        b2: f32,
        z1: f32,
        z2: f32,
    }
    
    impl BiQuadFilter {
        pub fn new_lowpass(frequency: f32, sample_rate: f32, q: f32) -> Self {
            let w0 = 2.0 * PI * frequency / sample_rate;
            let sin_w0 = w0.sin();
            let cos_w0 = w0.cos();
            let alpha = sin_w0 / (2.0 * q);
            
            let b0 = (1.0 - cos_w0) / 2.0;
            let b1 = 1.0 - cos_w0;
            let b2 = (1.0 - cos_w0) / 2.0;
            let a0 = 1.0 + alpha;
            let a1 = -2.0 * cos_w0;
            let a2 = 1.0 - alpha;
            
            BiQuadFilter {
                a1: a1 / a0,
                a2: a2 / a0,
                b0: b0 / a0,
                b1: b1 / a0,
                b2: b2 / a0,
                z1: 0.0,
                z2: 0.0,
            }
        }
        
        pub fn process(&mut self, input: f32) -> f32 {
            let output = self.b0 * input + self.z1;
            self.z1 = self.b1 * input - self.a1 * output + self.z2;
            self.z2 = self.b2 * input - self.a2 * output;
            output
        }
    }
}

pub mod utils {
    pub fn midi_to_frequency(note: u8) -> f32 {
        let semitones = (note as f32) - 69.0;
        440.0 * 2.0_f32.powf(semitones / 12.0)
    }
    
    pub fn velocity_to_amplitude(velocity: u8) -> f32 {
        velocity as f32 / 127.0
    }
    
    pub fn db_to_linear(db: f32) -> f32 {
        10.0_f32.powf(db / 20.0)
    }
    
    pub fn linear_to_db(linear: f32) -> f32 {
        20.0 * linear.log10()
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use synthesis::*;
    
    #[test]
    fn test_oscillator_frequency() {
        let mut osc = SimpleOscillator::new(440.0, WaveType::Sine);
        osc.set_active(true);
        
        let mut sum = 0.0;
        for _ in 0..44100 {
            sum += osc.tick().abs();
        }
        
        // Should have generated one second of audio
        assert!(sum > 0.0);
    }
    
    #[test]
    fn test_envelope_adsr() {
        use envelope::*;
        
        let mut env = ADSREnvelope::new(0.01, 0.1, 0.5, 0.1);
        
        env.note_on();
        assert!(!env.is_idle());
        
        // Simulate some ticks
        for _ in 0..44100 {
            env.tick(44100.0);
        }
        
        env.note_off();
        assert!(!env.is_idle());
    }
    
    #[test]
    fn test_midi_frequency() {
        use utils::*;
        
        // A4 (MIDI note 69) should be 440 Hz
        let freq = midi_to_frequency(69);
        assert!((freq - 440.0).abs() < 0.01);
        
        // A3 should be 220 Hz
        let freq = midi_to_frequency(57);
        assert!((freq - 220.0).abs() < 0.01);
    }
}
