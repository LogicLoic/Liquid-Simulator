#include "Pixel.hpp"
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

void Pixel::ExpandCalculate() {
    //Ignore direction for now
    int n = neighborCount;
    double distributedAmount = amount / (n + 1);
    expandAmounts.clear();
    for (int i = 0; i < 9; i++) {
        expandAmounts.push_back(distributedAmount);
    }
}

