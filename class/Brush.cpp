#include "Brush.hpp"
#include "Map.hpp"
#include <algorithm>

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

void Brush::Apply(Map& map, int centerX, int centerY) const {
    if (type == BrushType::Emitter)
        return;

    const int firstOffset = -(size - 1) / 2;
    const int lastOffset = size / 2;
    const int radius = size / 2;
    const int width = map.GetWidth();
    const int height = map.GetHeight();

    for (int offsetY = firstOffset; offsetY <= lastOffset; ++offsetY) {
        for (int offsetX = firstOffset; offsetX <= lastOffset; ++offsetX) {
            if (shape == BrushShape::Circle &&
                offsetX * offsetX + offsetY * offsetY > radius * radius)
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