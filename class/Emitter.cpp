#include "Emitter.hpp"
#include <cmath>

Emitter::Emitter(int x, int y, sf::Color color, double amount, double interval,
    bool additional, double elapsed)
    : Unit(x, y), amount(amount), interval(interval), elapsed(elapsed),
      additional(additional), color(color) {}

double Emitter::Emit(double deltaTime) {
    elapsed += deltaTime;
    if (elapsed < interval)
        return 0.0;

    const double emissionCount = std::floor(elapsed / interval);
    elapsed = std::fmod(elapsed, interval);
    return additional ? amount * emissionCount : amount;
}
