#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>
#include <SFML/Graphics.hpp>
#include "Map.hpp"
#include "Panel.hpp"
class Main
{
public:
    Main(unsigned int width, unsigned int height);
    ~Main();
    void NextFrame(sf::RenderWindow& window);
    void Event(sf::RenderWindow&window, bool& isDragging);
    void Loop(sf::RenderWindow& window, unsigned int width, unsigned int height);
private:
    struct EmitterSource {
        int x;
        int y;
        sf::Color color;
        double amount;
        double interval;
        double elapsed;
        bool additional;
    };

    void ApplyBrush(int centerX, int centerY, unsigned int width, unsigned int height);
    void ApplyEmitter(const EmitterSource& emitter, unsigned int width, unsigned int height);
    void UpdateEmitters(double deltaTime, unsigned int width, unsigned int height);
    void ClearRequestedPixels();
    void SaveMap(sf::RenderWindow& window);
    void LoadMap(sf::RenderWindow& window);
    void ImportImage(sf::RenderWindow& window);

    Map map;
    sf::Texture texture;
    sf::Sprite sprite;
    std::vector<std::uint8_t> framePixels;
    Panel panel;
    std::vector<EmitterSource> emitters;
    bool pendingEmitterPlacement = false;
    sf::Vector2i pendingEmitterPosition;
    std::uint64_t frameNumber = 0;
};
