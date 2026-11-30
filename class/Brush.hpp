#pragma once

#include <SFML/Graphics.hpp>

enum class BrushType {
    Liquid,
    Erase,
    Wall,
    Emitter
};

enum class BrushShape {
    Circle,
    Square
};

class Map;

class Brush
{
public:
    Brush();
    ~Brush();
    double GetAmount() const { return amount; }
    sf::Color GetColor() const { return color; }
    BrushType GetType() const { return type; }
    BrushShape GetShape() const { return shape; }
    int GetSize() const { return size; }
    void RefreshInfos(double amount, sf::Color color, BrushType type,
        int size, BrushShape shape);
    void Apply(Map& map, int centerX, int centerY) const;
private:
    double amount;
    sf::Color color;
    BrushType type;
    int size;
    BrushShape shape;
};
