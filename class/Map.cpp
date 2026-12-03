#include "Map.hpp"
#include <cmath>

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


void Map::Update(double directionalBlend) {
    const int width = this->width;
    const int height = this->height;

    static constexpr int dx[8] = {1, -1, 0, 0, 1, 1, -1, -1};
    static constexpr int dy[8] = {0, 0, 1, -1, 1, -1, 1, -1};
    static constexpr float weights[8] = {
        1.0f, 1.0f, 1.0f, 1.0f, 0.707f, 0.707f, 0.707f, 0.707f
    };
    const float directionalStrength = 0.75f * static_cast<float>(
        std::clamp(directionalBlend, 0.0, 1.0));
    static constexpr float diffusionRate = 0.05f;

    #pragma omp parallel for schedule(static)
    for (int y = 0; y < height; y++) {
        auto& nextRow = pixels_next[y];
        for (int x = 0; x < width; x++) {
            if (pixels[y][x].isWall()) {
                nextRow[x].SetWall(true);
                nextRow[x].SetColor(sf::Color(110, 110, 110));
                continue;
            }

            sf::Color liquidColors[9];
            float liquidAmounts[9] = {};
            float liquidDirectionX[9] = {};
            float liquidDirectionY[9] = {};
            float liquidDirectionMagnitude[9] = {};
            int liquidCount = 0;

            const int firstSourceY = y > 0 ? y - 1 : 0;
            const int lastSourceY = y + 1 < height ? y + 1 : height - 1;
            const int firstSourceX = x > 0 ? x - 1 : 0;
            const int lastSourceX = x + 1 < width ? x + 1 : width - 1;

            for (int sourceY = firstSourceY; sourceY <= lastSourceY; sourceY++) {
                const auto& sourceRow = pixels[sourceY];
                for (int sourceX = firstSourceX; sourceX <= lastSourceX; sourceX++) {
                    const Pixel& source = sourceRow[sourceX];
                    if (source.isWall())
                        continue;
                    const float value = static_cast<float>(source.GetAmount());
                    if (value <= 0.0f)
                        continue;

                    const sf::Color sourceColor = source.GetColor();
                    float amount = 0.0f;
                    float flowX = 0.0f;
                    float flowY = 0.0f;

                    if (sourceX == x && sourceY == y) {
                        float totalDistributed = 0.0f;
                        for (int i = 0; i < 8; i++) {
                            const int nx = x + dx[i];
                            const int ny = y + dy[i];
                            if (nx < 0 || nx >= width || ny < 0 || ny >= height ||
                                pixels[ny][nx].isWall())
                                continue;

                            const float directionX = static_cast<float>(dx[i]);
                            const float directionY = static_cast<float>(dy[i]);
                            const float directionLength = std::sqrt(
                                directionX * directionX + directionY * directionY);
                            const float alignment =
                                (directionX * static_cast<float>(source.GetDirectionX()) +
                                    directionY * static_cast<float>(source.GetDirectionY())) /
                                directionLength;
                            const float directionalWeight =
                                1.0f + directionalStrength * alignment;
                            totalDistributed += value * diffusionRate * weights[i] *
                                directionalWeight;
                        }

                        amount = value - totalDistributed;
                        if (amount < 0.0f)
                            amount = 0.0f;
                        flowX = amount * static_cast<float>(source.GetDirectionX());
                        flowY = amount * static_cast<float>(source.GetDirectionY());
                    } else {
                        const int offsetX = x - sourceX;
                        const int offsetY = y - sourceY;
                        const float directionX = static_cast<float>(offsetX);
                        const float directionY = static_cast<float>(offsetY);
                        const float directionLength = std::sqrt(
                            directionX * directionX + directionY * directionY);
                        const float alignment =
                            (directionX * static_cast<float>(source.GetDirectionX()) +
                                directionY * static_cast<float>(source.GetDirectionY())) /
                            directionLength;
                        const float directionalWeight =
                            1.0f + directionalStrength * alignment;
                        const float weight = offsetX != 0 && offsetY != 0 ? 0.707f : 1.0f;
                        amount = value * diffusionRate * weight * directionalWeight;
                        flowX = amount * directionX / directionLength;
                        flowY = amount * directionY / directionLength;
                    }

                    int colorIndex = 0;
                    while (colorIndex < liquidCount && liquidColors[colorIndex] != sourceColor)
                        ++colorIndex;
                    if (colorIndex == liquidCount) {
                        liquidColors[liquidCount] = sourceColor;
                        ++liquidCount;
                    }
                    liquidAmounts[colorIndex] += amount;
                    liquidDirectionX[colorIndex] += flowX;
                    liquidDirectionY[colorIndex] += flowY;
                    if (sourceX == x && sourceY == y) {
                        if (source.HasDirection())
                            liquidDirectionMagnitude[colorIndex] += amount;
                    } else {
                        liquidDirectionMagnitude[colorIndex] += amount;
                    }
                }
            }

            int winningColor = -1;
            float opposingAmount = 0.0f;
            for (int i = 0; i < liquidCount; ++i) {
                if (winningColor < 0 || liquidAmounts[i] > liquidAmounts[winningColor])
                    winningColor = i;
            }

            float targetAmount = 0.0f;
            sf::Color targetColor = pixels[y][x].GetColor();
            if (winningColor >= 0) {
                for (int i = 0; i < liquidCount; ++i) {
                    if (i != winningColor)
                        opposingAmount += liquidAmounts[i];
                }
                targetAmount = liquidAmounts[winningColor] - opposingAmount;
                if (targetAmount > 0.0f) {
                    targetColor = liquidColors[winningColor];
                } else {
                    targetAmount = 0.0f;
                }
            }

            nextRow[x].SetAmount(targetAmount);
            nextRow[x].SetColor(targetColor);
            if (targetAmount > 0.0f && winningColor >= 0) {
                const float directionX = liquidDirectionX[winningColor];
                const float directionY = liquidDirectionY[winningColor];
                const float directionMagnitude = std::sqrt(
                    directionX * directionX + directionY * directionY);
                if (directionMagnitude >
                    liquidDirectionMagnitude[winningColor] * 1.0e-4f) {
                    nextRow[x].SetDirection(std::atan2(directionY, directionX));
                } else {
                    nextRow[x].ClearDirection();
                }
            } else {
                nextRow[x].ClearDirection();
            }
            nextRow[x].SetWall(false);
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
