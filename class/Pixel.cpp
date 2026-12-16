#include "Pixel.hpp"
#include <algorithm>
#include <cmath>

Pixel::Pixel()
:
amount(0.0),
direction(0.0),
directionX(0.0),
directionY(0.0),
hasDirection(false),
neighborCount(0),
Wall(false)
{}

Pixel::~Pixel() {}

void Pixel::SetDirection(double direction) {
    this->direction = direction;
    directionX = std::cos(direction);
    directionY = std::sin(direction);
    hasDirection = true;
}

void Pixel::SetDirectionComponents(double direction, double directionX, double directionY) {
    this->direction = direction;
    this->directionX = directionX;
    this->directionY = directionY;
    hasDirection = true;
}

void Pixel::ClearDirection() {
    direction = 0.0;
    directionX = 0.0;
    directionY = 0.0;
    hasDirection = false;
}

void Pixel::SetNeighborCount(int count) {
    neighborCount = std::clamp(count, 0, 8);
}

void Pixel::ExpandCalculate() {
    expandAmounts.fill(amount / (neighborCount + 1));
}

void Pixel::ExpandCalculate(const std::array<double, 9>& neighborWeights) {
    double totalWeight = static_cast<double>(neighborCount + 1);
    for (std::size_t i = 0; i < neighborWeights.size(); ++i) {
        if (i != 4 && neighborWeights[i] > 0.0)
            totalWeight += neighborWeights[i] - 1.0;
    }

    expandAmounts.fill(0.0);
    expandAmounts[4] = amount / totalWeight;
    for (std::size_t i = 0; i < neighborWeights.size(); ++i) {
        if (i != 4 && neighborWeights[i] > 0.0)
            expandAmounts[i] = amount * neighborWeights[i] / totalWeight;
    }
}

