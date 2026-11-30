#pragma once

#include "Unit.hpp"
#include <SFML/Graphics.hpp>

class Emitter : public Unit
{
public:
    Emitter(int x, int y, sf::Color color, double amount, double interval,
        bool additional, double elapsed = 0.0);
    double Emit(double deltaTime);
    double GetAmount() const { return amount; }
    double GetInterval() const { return interval; }
    double GetElapsed() const { return elapsed; }
    sf::Color GetColor() const { return color; }
    bool GetAdditional() const { return additional; }

private:
    double amount;
    double interval;
    double elapsed;
    bool additional;
    sf::Color color;
};
