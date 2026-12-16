#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>
#include <SFML/Graphics.hpp>
#include "Brush.hpp"
#include "Emitter.hpp"
#include "Map.hpp"
#include "Panel.hpp"
class Main
{
public:
    Main(unsigned int width, unsigned int height, bool fullscreen);
    ~Main();
    void NextFrame(sf::RenderWindow& window);
    void Event(sf::RenderWindow&window, bool& isDragging);
    void Loop(sf::RenderWindow& window, unsigned int width, unsigned int height);
private:
    void UpdateCanvasView(sf::RenderWindow& window);
    bool ScreenToMapPosition(sf::RenderWindow& window, sf::Vector2i screenPosition,
        sf::Vector2i& mapPosition);
    void ApplyEmitter(const Emitter& emitter, double amount,
        unsigned int width, unsigned int height);
    void UpdateEmitters(double deltaTime, unsigned int width, unsigned int height);
    void ClearRequestedPixels();
    void SaveMap(sf::RenderWindow& window);
    void LoadMap(sf::RenderWindow& window);
    void ImportImage(sf::RenderWindow& window);

    Map map;
    sf::Texture texture;
    sf::Sprite sprite;
    sf::View canvasView;
    std::vector<std::uint8_t> framePixels;
    Panel panel;
    Brush brush;
    std::vector<Emitter> emitters;
    bool pendingEmitterPlacement = false;
    sf::Vector2i pendingEmitterPosition;
    std::uint64_t frameNumber = 0;
    double simulationUpdateAccumulator = 0.0;
};
