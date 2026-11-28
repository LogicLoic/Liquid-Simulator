#include "Map.hpp"

Map::Map(int width, int height)
:
width(width),
height(height)
{
    pixels.resize(height);
    pixels_next.resize(height);
    for (int i = 0; i < height; i++) {
        pixels[i].resize(width);
        pixels_next[i].resize(width);
    }
}


Map::~Map() {}


void Map::Update() {
    const int width = this->width;
    const int height = this->height;

    static constexpr int dx[8] = {1, -1, 0, 0, 1, 1, -1, -1};
    static constexpr int dy[8] = {0, 0, 1, -1, 1, -1, 1, -1};
    static constexpr float weights[8] = {
        1.0f, 1.0f, 1.0f, 1.0f, 0.707f, 0.707f, 0.707f, 0.707f
    };

    for (int y = 0; y < height; y++) {
        auto& nextRow = pixels_next[y];
        for (int x = 0; x < width; x++) {
            nextRow[x].SetAmount(0.0f);
        }
    }

    for (int y = 0; y < height; y++) {
        const auto& sourceRow = pixels[y];
        for (int x = 0; x < width; x++) {
            const Pixel& source = sourceRow[x];
            float value = source.GetAmount();
            sf::Color sourceColor = source.GetColor();

            if (value <= 0.0f)
                continue;

            float totalDistributed = 0.0f;

            for (int i = 0; i < 8; i++) {
                int nx = x + dx[i];
                int ny = y + dy[i];

                if (nx < 0 || nx >= width || ny < 0 || ny >= height)
                    continue;

                float amount = value * 0.05f * weights[i];

                Pixel& target = pixels_next[ny][nx];
                float targetAmount = target.GetAmount();
                sf::Color targetColor = target.GetColor();

                if (targetColor != sourceColor) {
                    targetAmount -= amount;
                    if (targetAmount < 0.0f) {
                        targetAmount = -targetAmount;
                        targetColor = sourceColor;
                    }
                } else {
                    targetAmount += amount;
                }

                target.SetAmount(targetAmount);
                double transparency = (targetAmount / 1000.0) * 255.0;
                if (transparency > 255.0) transparency = 255.0;
                target.SetColor(targetColor, transparency);

                totalDistributed += amount;
            }

            float remaining = value - totalDistributed;
            if (remaining < 0.0f) remaining = 0.0f;

            Pixel& self = pixels_next[y][x];
            float selfAmount = self.GetAmount() + remaining;
            self.SetAmount(selfAmount);
            double transparency = (selfAmount / 1000.0) * 255.0;
            if (transparency > 255.0) transparency = 255.0;
            self.SetColor(sourceColor, transparency);
        }
    }

    pixels.swap(pixels_next);
}


double Map::GetTotalAmount() {
    double sum = 0.0;
    for (int i = 0; i < height; i++) {
        for (int j = 0; j < width; j++) {
            sum += pixels[i][j].GetAmount();
        }
    }
    return sum;
}
