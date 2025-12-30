#include <iostream>
#include <vector>
#include <memory>
#include <array>
#include <cmath>
#include <fstream>
#include <thread>
#include <mutex>
#include <queue>
#include <chrono>
#include "SFML/Graphics.hpp"
#include "SFML/Audio.hpp"
#include "midifile/MidiFile.h"
#include "piano_core.hpp"
#include "waterfall_renderer.hpp"

class PianoEditor {
private:
    static constexpr int WINDOW_WIDTH = 1920;
    static constexpr int WINDOW_HEIGHT = 1080;
    static constexpr int PIANO_KEYS = 88;
    static constexpr int KEY_WIDTH = 30;
    static constexpr int WHITE_KEY_HEIGHT = 300;
    static constexpr int BLACK_KEY_HEIGHT = 190;
    
    sf::RenderWindow window;
    PianoCore pianoCore;
    WaterfallRenderer waterfallRenderer;
    
    // Key states for visualization
    std::array<float, PIANO_KEYS> keyActivation;
    std::array<sf::Color, PIANO_KEYS> keyColors;
    
    // MIDI data
    std::vector<MIDIEvent> midiEvents;
    size_t currentMidiEventIndex = 0;
    std::chrono::high_resolution_clock::time_point midiStartTime;
    bool isMidiPlaying = false;
    
    // UI state
    float zoom = 1.0f;
    float scrollOffset = 0.0f;
    bool showWaterfall = true;
    
    std::mutex dataMutex;

public:
    PianoEditor() 
        : window(sf::VideoMode(WINDOW_WIDTH, WINDOW_HEIGHT), "Piano Editor - 88 Keys"),
          pianoCore(),
          waterfallRenderer(WINDOW_WIDTH, WINDOW_HEIGHT - 350),
          keyActivation{},
          keyColors{}
    {
        window.setFramerateLimit(60);
        initializeKeyColors();
    }
    
    void initializeKeyColors() {
        // Assign colors to each key for waterfall visualization
        for (int i = 0; i < PIANO_KEYS; ++i) {
            float hue = (i / static_cast<float>(PIANO_KEYS)) * 360.0f;
            keyColors[i] = hslToRgb(hue, 0.8f, 0.5f);
        }
    }
    
    sf::Color hslToRgb(float h, float s, float l) {
        h = std::fmod(h, 360.0f) / 60.0f;
        float c = (1.0f - std::abs(2.0f * l - 1.0f)) * s;
        float x = c * (1.0f - std::abs(std::fmod(h, 2.0f) - 1.0f));
        float m = l - c / 2.0f;
        
        float r = 0, g = 0, b = 0;
        if (h < 1) { r = c; g = x; }
        else if (h < 2) { r = x; g = c; }
        else if (h < 3) { g = c; b = x; }
        else if (h < 4) { g = x; b = c; }
        else if (h < 5) { r = x; b = c; }
        else { r = c; b = x; }
        
        return sf::Color(
            static_cast<sf::Uint8>((r + m) * 255),
            static_cast<sf::Uint8>((g + m) * 255),
            static_cast<sf::Uint8>((b + m) * 255)
        );
    }
    
    void loadMIDIFile(const std::string& filename) {
        {
            std::lock_guard<std::mutex> lock(dataMutex);
            midiEvents.clear();
            currentMidiEventIndex = 0;
        }
        
        // MIDI loading logic
        std::cout << "Loading MIDI file: " << filename << std::endl;
        
        // This would integrate with a MIDI parser
        // For now, we'll have a placeholder
        try {
            parseMIDIFile(filename);
            std::cout << "Successfully loaded " << midiEvents.size() << " MIDI events" << std::endl;
        } catch (const std::exception& e) {
            std::cerr << "Error loading MIDI: " << e.what() << std::endl;
        }
    }
    
    void parseMIDIFile(const std::string& filename) {
        // Integration with midifile library
        // This parses MIDI file and populates midiEvents vector
        std::ifstream file(filename, std::ios::binary);
        if (!file.is_open()) {
            throw std::runtime_error("Cannot open MIDI file: " + filename);
        }
        
        // MIDI parsing would happen here
        // Populating midiEvents vector with note on/off events
    }
    
    void playMIDI() {
        if (midiEvents.empty()) return;
        
        std::lock_guard<std::mutex> lock(dataMutex);
        isMidiPlaying = true;
        currentMidiEventIndex = 0;
        midiStartTime = std::chrono::high_resolution_clock::now();
    }
    
    void stopMIDI() {
        std::lock_guard<std::mutex> lock(dataMutex);
        isMidiPlaying = false;
        currentMidiEventIndex = 0;
        std::fill(keyActivation.begin(), keyActivation.end(), 0.0f);
    }
    
    void handleMousePress(int x, int y) {
        // Convert pixel to MIDI note
        int keyIndex = (x / KEY_WIDTH) % PIANO_KEYS;
        if (keyIndex >= 0 && keyIndex < PIANO_KEYS) {
            int midiNote = 21 + keyIndex; // A0 = MIDI 21
            pianoCore.playNote(midiNote, 100);
            keyActivation[keyIndex] = 1.0f;
        }
    }
    
    void handleMouseRelease(int x, int y) {
        int keyIndex = (x / KEY_WIDTH) % PIANO_KEYS;
        if (keyIndex >= 0 && keyIndex < PIANO_KEYS) {
            int midiNote = 21 + keyIndex;
            pianoCore.stopNote(midiNote);
            keyActivation[keyIndex] = 0.0f;
        }
    }
    
    void processMIDIPlayback() {
        if (!isMidiPlaying || midiEvents.empty()) return;
        
        auto now = std::chrono::high_resolution_clock::now();
        auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
            now - midiStartTime
        ).count();
        
        std::lock_guard<std::mutex> lock(dataMutex);
        
        while (currentMidiEventIndex < midiEvents.size() &&
               midiEvents[currentMidiEventIndex].timestamp <= elapsed) {
            const auto& event = midiEvents[currentMidiEventIndex];
            
            if (event.type == MIDIEventType::NoteOn) {
                int keyIndex = event.note - 21;
                if (keyIndex >= 0 && keyIndex < PIANO_KEYS) {
                    pianoCore.playNote(event.note, event.velocity);
                    keyActivation[keyIndex] = 1.0f;
                    waterfallRenderer.addNote(keyIndex, event.velocity);
                }
            } else if (event.type == MIDIEventType::NoteOff) {
                int keyIndex = event.note - 21;
                if (keyIndex >= 0 && keyIndex < PIANO_KEYS) {
                    pianoCore.stopNote(event.note);
                    keyActivation[keyIndex] = 0.5f;
                }
            }
            currentMidiEventIndex++;
        }
    }
    
    void updateKeyActivations(float deltaTime) {
        // Decay activation values over time
        for (auto& activation : keyActivation) {
            activation = std::max(0.0f, activation - (deltaTime * 2.0f));
        }
    }
    
    void drawPianoKeyboard() {
        // Draw white keys (52 total on 88-key piano)
        int whiteKeyCount = 0;
        for (int i = 0; i < PIANO_KEYS; ++i) {
            if (isWhiteKey(i)) {
                sf::RectangleShape whiteKey(sf::Vector2f(KEY_WIDTH - 2, WHITE_KEY_HEIGHT));
                whiteKey.setPosition(i * KEY_WIDTH + 10, 50);
                
                float activation = keyActivation[i];
                sf::Color baseColor(255, 255, 255);
                sf::Color activeColor(200, 220, 255);
                sf::Color color(
                    static_cast<sf::Uint8>(baseColor.r - activation * 55),
                    static_cast<sf::Uint8>(baseColor.g - activation * 35),
                    static_cast<sf::Uint8>(baseColor.b - activation * 0)
                );
                
                whiteKey.setFillColor(color);
                whiteKey.setOutlineColor(sf::Color::Black);
                whiteKey.setOutlineThickness(2.0f);
                window.draw(whiteKey);
            }
        }
        
        // Draw black keys
        for (int i = 0; i < PIANO_KEYS; ++i) {
            if (!isWhiteKey(i)) {
                sf::RectangleShape blackKey(sf::Vector2f(KEY_WIDTH - 4, BLACK_KEY_HEIGHT));
                blackKey.setPosition(i * KEY_WIDTH + 12, 50);
                
                float activation = keyActivation[i];
                sf::Color baseColor(40, 40, 40);
                sf::Color activeColor(100, 150, 200);
                sf::Color color(
                    static_cast<sf::Uint8>(baseColor.r + activation * 60),
                    static_cast<sf::Uint8>(baseColor.g + activation * 110),
                    static_cast<sf::Uint8>(baseColor.b + activation * 160)
                );
                
                blackKey.setFillColor(color);
                blackKey.setOutlineColor(sf::Color::Black);
                blackKey.setOutlineThickness(1.0f);
                window.draw(blackKey);
            }
        }
    }
    
    bool isWhiteKey(int keyIndex) {
        // Piano key pattern repeats every 12 semitones
        int noteInOctave = (21 + keyIndex) % 12;
        // White keys: C, D, E, F, G, A, B
        return noteInOctave == 0 || noteInOctave == 2 || noteInOctave == 4 ||
               noteInOctave == 5 || noteInOctave == 7 || noteInOctave == 9 || noteInOctave == 11;
    }
    
    void drawWaterfall() {
        if (showWaterfall) {
            waterfallRenderer.render(window, keyActivation, keyColors);
        }
    }
    
    void drawUI() {
        // Status bar with file info and controls
        sf::RectangleShape statusBar(sf::Vector2f(WINDOW_WIDTH, 40));
        statusBar.setPosition(0, WINDOW_HEIGHT - 40);
        statusBar.setFillColor(sf::Color::Black);
        window.draw(statusBar);
        
        // Mode indicators
        std::string statusText = "Piano Editor | MIDI: ";
        statusText += isMidiPlaying ? "PLAYING" : "STOPPED";
        statusText += " | Events: " + std::to_string(midiEvents.size());
        
        // This would use a font to render text
        // window.draw(statusText);
    }
    
    void handleInput() {
        sf::Event event;
        while (window.pollEvent(event)) {
            switch (event.type) {
                case sf::Event::Closed:
                    window.close();
                    break;
                case sf::Event::MouseButtonPressed:
                    if (event.mouseButton.y < WINDOW_HEIGHT - 350) {
                        handleMousePress(event.mouseButton.x, event.mouseButton.y);
                    }
                    break;
                case sf::Event::MouseButtonReleased:
                    handleMouseRelease(event.mouseButton.x, event.mouseButton.y);
                    break;
                case sf::Event::KeyPressed:
                    handleKeyboardShortcut(event.key.code);
                    break;
                default:
                    break;
            }
        }
    }
    
    void handleKeyboardShortcut(sf::Keyboard::Key key) {
        switch (key) {
            case sf::Keyboard::Space:
                isMidiPlaying ? stopMIDI() : playMIDI();
                break;
            case sf::Keyboard::O:
                // Load MIDI file dialog would go here
                std::cout << "Open MIDI file (implement file dialog)" << std::endl;
                break;
            case sf::Keyboard::W:
                showWaterfall = !showWaterfall;
                break;
            case sf::Keyboard::Escape:
                window.close();
                break;
            default:
                break;
        }
    }
    
    void run() {
        sf::Clock clock;
        
        while (window.isOpen()) {
            float deltaTime = clock.restart().asSeconds();
            
            handleInput();
            processMIDIPlayback();
            updateKeyActivations(deltaTime);
            
            window.clear(sf::Color(30, 30, 35));
            
            drawWaterfall();
            drawPianoKeyboard();
            drawUI();
            
            window.display();
        }
    }
};

int main(int argc, char* argv[]) {
    try {
        PianoEditor editor;
        
        // Load MIDI file if provided as command line argument
        if (argc > 1) {
            editor.loadMIDIFile(argv[1]);
        }
        
        editor.run();
    } catch (const std::exception& e) {
        std::cerr << "Fatal error: " << e.what() << std::endl;
        return 1;
    }
    
    return 0;
}
