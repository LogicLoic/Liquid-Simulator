#pragma once

#include <vector>

class Unit
{
public:
    explicit Unit(int x = 0, int y = 0);
    virtual ~Unit();
    std::vector<int> GetCoords() const { return {x, y}; }
    int GetX() const { return x; }
    int GetY() const { return y; }
    void SetCoords(int x, int y);

private:
    int x;
    int y;
};
