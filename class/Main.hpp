#pragma once

#include <cstddef>
#include <vector>
#include <SFML/Graphics.hpp>
#include "Map.hpp"
#include "Brush.hpp"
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
    Map map;
    sf::VertexArray vertices;
    Brush brush;
    Panel panel;
    double maxAmount = 1000.0;
};
