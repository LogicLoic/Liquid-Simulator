#pragma once

#include <SFML/Graphics.hpp>
#include <cstddef>
#include <cstdint>
#include <vector>

enum class BrushType {
    Liquid,
    Erase,
    Wall,
    Emitter
};

enum class BrushShape {
    Circle,
    Square,
    Triangle,
    Diamond,
    Cross,
    Custom
};

class Map;

class Brush
{
public:
    static constexpr std::size_t CustomPatternSize = 16;

    Brush();
    ~Brush();
    double GetAmount() const { return amount; }
    sf::Color GetColor() const { return color; }
    BrushType GetType() const { return type; }
    BrushShape GetShape() const { return shape; }
    int GetSize() const { return size; }
    void RefreshInfos(double amount, sf::Color color, BrushType type,
        int size, BrushShape shape);
    void Apply(Map& map, int centerX, int centerY,
        const std::vector<std::uint8_t>& customPattern) const;
private:
    double amount;
    sf::Color color;
    BrushType type;
    int size;
    BrushShape shape;
};
