#include "Brush.hpp"
#include "Map.hpp"
#include <algorithm>
#include <cstdlib>

Brush::Brush() :
amount(100.0), color(sf::Color(0, 255, 255)), type(BrushType::Liquid),
size(5), shape(BrushShape::Circle)
{}

Brush::~Brush() {}

void Brush::RefreshInfos(double amount, sf::Color color, BrushType type,
    int size, BrushShape shape) {
    this->amount = amount;
    this->color = color;
    this->type = type;
    this->size = std::max(1, size);
    this->shape = shape;
}

void Brush::Apply(Map& map, int centerX, int centerY,
    const std::vector<std::uint8_t>& customPattern) const {
    if (type == BrushType::Emitter)
        return;

    const int firstOffset = -(size - 1) / 2;
    const int lastOffset = size / 2;
    const int radius = size / 2;
    const int width = map.GetWidth();
    const int height = map.GetHeight();

    for (int offsetY = firstOffset; offsetY <= lastOffset; ++offsetY) {
        for (int offsetX = firstOffset; offsetX <= lastOffset; ++offsetX) {
            bool included = true;
            switch (shape) {
            case BrushShape::Circle:
                included = offsetX * offsetX + offsetY * offsetY <= radius * radius;
                break;
            case BrushShape::Square:
                break;
            case BrushShape::Triangle: {
                const int row = offsetY - firstOffset;
                const float halfWidth = size > 1
                    ? static_cast<float>(row * radius) / static_cast<float>(size - 1)
                    : 0.0f;
                included = static_cast<float>(std::abs(offsetX)) <= halfWidth;
                break;
            }
            case BrushShape::Diamond:
                included = std::abs(offsetX) + std::abs(offsetY) <= radius;
                break;
            case BrushShape::Cross:
                included = offsetX == 0 || offsetY == 0;
                break;
            case BrushShape::Custom: {
                const int patternSize = static_cast<int>(CustomPatternSize);
                const int column = (offsetX - firstOffset) * patternSize / size;
                const int row = (offsetY - firstOffset) * patternSize / size;
                const std::size_t patternIndex =
                    static_cast<std::size_t>(row) * CustomPatternSize +
                    static_cast<std::size_t>(column);
                included = customPattern.size() == CustomPatternSize * CustomPatternSize &&
                    customPattern[patternIndex] != 0;
                break;
            }
            }
            if (!included)
                continue;
            const int x = centerX + offsetX;
            const int y = centerY + offsetY;
            if (x < 0 || x >= width || y < 0 || y >= height)
                continue;

            Pixel& pixel = map.GetPixels()[y][x];
            switch (type) {
            case BrushType::Liquid:
                pixel.SetWall(false);
                pixel.SetColor(color);
                pixel.SetAmount(amount);
                pixel.ClearDirection();
                break;
            case BrushType::Erase:
                pixel.SetAmount(0.0);
                pixel.SetWall(false);
                break;
            case BrushType::Wall:
                pixel.SetWall(true);
                pixel.SetColor(sf::Color(110, 110, 110));
                break;
            case BrushType::Emitter:
                break;
            }
        }
    }
}