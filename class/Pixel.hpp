#pragma once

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

    sf::Color GetColor() const { return color; }
    void SetColor(sf::Color color) { this->color = color; }

    std::vector<double> Expand() const { return expandAmounts; }

    bool isWall() const { return Wall; }
    void SetWall(bool isWall) { Wall = isWall; if (isWall) amount = 0.0; }

    void ExpandCalculate();
private:
    double amount;
    double direction;
    sf::Color color;
    std::vector<double> expandAmounts;
    int neighborCount;
    bool Wall;
};
