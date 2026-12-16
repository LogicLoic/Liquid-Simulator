#pragma once

#include <array>
#include <string>
#include <vector>
#include <SFML/Graphics.hpp>
class Pixel
{
public:
    Pixel();
    ~Pixel();

    double GetAmount() const  { return amount; }
    void SetAmount(double amount) { this->amount = amount; }

    double GetDirection() const { return direction; }
    double GetDirectionX() const { return directionX; }
    double GetDirectionY() const { return directionY; }
    bool HasDirection() const { return hasDirection; }
    void SetDirection(double direction);
    void SetDirectionComponents(double direction, double directionX, double directionY);
    void ClearDirection();

    sf::Color GetColor() const { return color; }
    void SetColor(sf::Color color) { this->color = color; }

    const std::array<double, 9>& Expand() const { return expandAmounts; }

    bool isWall() const { return Wall; }
    void SetWall(bool isWall) {
        Wall = isWall;
        if (isWall) {
            amount = 0.0;
            ClearDirection();
        }
    }

    void SetNeighborCount(int count);
    void ExpandCalculate();
    void ExpandCalculate(const std::array<double, 9>& neighborWeights);
private:
    double amount;
    double direction;
    double directionX;
    double directionY;
    bool hasDirection;
    sf::Color color;
    std::array<double, 9> expandAmounts{};
    int neighborCount;
    bool Wall;
};
