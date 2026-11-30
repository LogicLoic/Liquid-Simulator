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
    void ApplyBrush(int centerX, int centerY, unsigned int width, unsigned int height);
    void ClearRequestedPixels();

    Map map;
    sf::Texture texture;
    sf::Sprite sprite;
    std::vector<std::uint8_t> framePixels;
    Panel panel;
    std::uint64_t frameNumber = 0;
    double emitterElapsed = 0.0;
};
