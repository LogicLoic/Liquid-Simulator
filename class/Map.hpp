#pragma once

#include <vector>
#include "Pixel.hpp"
#include "Unit.hpp"
class Map
{
public:
    Map(int width, int height);
    ~Map();
    int GetWidth() { return width; }
    int GetHeight() { return height; }
    void Update(double directionalBlend = 1.0, unsigned int steps = 1);
    double GetTotalAmount();
    bool IsUsingCuda() const { return usingCuda; }
    std::vector<std::vector<Pixel>>& GetPixels() {
        gpuStateDirty = true;
        return pixels;
    }
    const std::vector<std::vector<Pixel>>& GetPixelsReadOnly() const { return pixels; }

private:
    int width;
    int height;
    std::vector<std::vector<Pixel> > pixels;
    std::vector<std::vector<Pixel>> pixels_next;
    std::vector<Unit> units;
    bool usingCuda = false;
    bool gpuStateDirty = true;
};
