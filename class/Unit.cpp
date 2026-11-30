#include "Unit.hpp"

Unit::Unit(int x, int y) : x(x), y(y) {}
Unit::~Unit() {}

void Unit::SetCoords(int x, int y) {
    this->x = x;
    this->y = y;
}
