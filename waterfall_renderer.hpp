// waterfall_renderer.hpp - Real-time waterfall MIDI visualization
#pragma once

#include "SFML/Graphics.hpp"
#include <vector>
#include <array>
#include <deque>

class WaterfallRenderer {
private:
    static constexpr int MAX_KEYS = 88;
    static constexpr float NOTE_HEIGHT = 15.0f;
    static constexpr float FALL_SPEED = 2.0f;
    
    struct WaterfallNote {
        int keyIndex;
        uint8_t velocity;
        float yPosition;
        float decayFactor;
        bool active;
    };
    
    int screenWidth;
    int screenHeight;
    std::deque<WaterfallNote> activeNotes;
    std::vector<sf::VertexArray> renderBuffer;
    float scrollOffset;
    
public:
    WaterfallRenderer(int width, int height) 
        : screenWidth(width), screenHeight(height), scrollOffset(0.0f) {
        renderBuffer.reserve(MAX_KEYS);
    }
    
    void addNote(int keyIndex, uint8_t velocity) {
        if (keyIndex < 0 || keyIndex >= MAX_KEYS) return;
        
        WaterfallNote note;
        note.keyIndex = keyIndex;
        note.velocity = velocity;
        note.yPosition = 0.0f; // Start at top
        note.decayFactor = 1.0f;
        note.active = true;
        
        activeNotes.push_back(note);
    }
    
    void update(float deltaTime) {
        scrollOffset -= FALL_SPEED * deltaTime * 60.0f; // Normalize to 60 FPS
        
        // Update and remove inactive notes
        for (auto it = activeNotes.begin(); it != activeNotes.end();) {
            it->yPosition += FALL_SPEED * deltaTime * 60.0f;
            it->decayFactor *= 0.98f;
            
            // Remove if off-screen and faded
            if (it->yPosition > screenHeight || it->decayFactor < 0.01f) {
                it = activeNotes.erase(it);
            } else {
                ++it;
            }
        }
    }
    
    void render(sf::RenderWindow& window, 
                const std::array<float, 88>& keyActivations,
                const std::array<sf::Color, 88>& keyColors) {
        
        // Draw background
        sf::RectangleShape background(sf::Vector2f(screenWidth, screenHeight));
        background.setFillColor(sf::Color(20, 20, 25));
        background.setPosition(0, 0);
        window.draw(background);
        
        // Draw grid lines for each key
        float keyWidth = static_cast<float>(screenWidth) / MAX_KEYS;
        
        for (int i = 0; i <= MAX_KEYS; ++i) {
            sf::VertexArray line(sf::Lines, 2);
            float x = i * keyWidth;
            
            // Darker grid lines
            line[0].position = sf::Vector2f(x, 0);
            line[1].position = sf::Vector2f(x, screenHeight);
            line[0].color = sf::Color(50, 50, 55);
            line[1].color = sf::Color(50, 50, 55);
            
            window.draw(line);
        }
        
        // Draw waterfall notes
        for (const auto& note : activeNotes) {
            sf::RectangleShape noteRect(
                sf::Vector2f(keyWidth - 2.0f, NOTE_HEIGHT)
            );
            
            float x = note.keyIndex * keyWidth + 1.0f;
            float y = note.yPosition;
            
            noteRect.setPosition(x, y);
            
            // Color based on key with velocity influence
            sf::Color noteColor = keyColors[note.keyIndex];
            
            // Apply decay
            noteColor.r = static_cast<sf::Uint8>(noteColor.r * note.decayFactor);
            noteColor.g = static_cast<sf::Uint8>(noteColor.g * note.decayFactor);
            noteColor.b = static_cast<sf::Uint8>(noteColor.b * note.decayFactor);
            
            // Add glow effect based on velocity
            int glowIntensity = static_cast<int>(note.velocity * note.decayFactor * 2);
            
            noteRect.setFillColor(noteColor);
            window.draw(noteRect);
            
            // Draw glow outline
            sf::Color glowColor = noteColor;
            glowColor.a = glowIntensity;
            noteRect.setOutlineColor(glowColor);
            noteRect.setOutlineThickness(1.0f);
            window.draw(noteRect);
        }
        
        // Draw key activation indicators at bottom
        for (int i = 0; i < MAX_KEYS; ++i) {
            if (keyActivations[i] > 0.01f) {
                sf::RectangleShape indicator(
                    sf::Vector2f(keyWidth - 2.0f, 4.0f)
                );
                
                float x = i * keyWidth + 1.0f;
                indicator.setPosition(x, screenHeight - 8.0f);
                
                sf::Color indicatorColor = keyColors[i];
                indicatorColor.a = static_cast<sf::Uint8>(keyActivations[i] * 255);
                
                indicator.setFillColor(indicatorColor);
                window.draw(indicator);
            }
        }
        
        // Draw playhead line
        sf::VertexArray playhead(sf::Lines, 2);
        playhead[0].position = sf::Vector2f(0, screenHeight * 0.2f);
        playhead[1].position = sf::Vector2f(screenWidth, screenHeight * 0.2f);
        playhead[0].color = sf::Color::Green;
        playhead[1].color = sf::Color::Green;
        window.draw(playhead);
    }
    
    size_t getActiveNoteCount() const {
        return activeNotes.size();
    }
    
    void clear() {
        activeNotes.clear();
        scrollOffset = 0.0f;
    }
};
