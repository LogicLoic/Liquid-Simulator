#include "Main.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <string>
#include <unordered_map>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <commdlg.h>
#endif

namespace {
constexpr char SaveMagic[] = "LSIMAP01";
constexpr std::uint32_t SaveVersion = 3;
constexpr std::uint32_t MaximumLiquidCount = 4096;
constexpr std::uint32_t MaximumEmitterCount = 100000;
constexpr std::uint32_t MaximumLiquidNameLength = 256;

template <typename T>
bool WriteValue(std::ostream& output, const T& value) {
    output.write(reinterpret_cast<const char*>(&value), sizeof(value));
    return static_cast<bool>(output);
}

template <typename T>
bool ReadValue(std::istream& input, T& value) {
    input.read(reinterpret_cast<char*>(&value), sizeof(value));
    return static_cast<bool>(input);
}

bool WriteColor(std::ostream& output, sf::Color color) {
    const std::uint8_t channels[] = {color.r, color.g, color.b, color.a};
    output.write(reinterpret_cast<const char*>(channels), sizeof(channels));
    return static_cast<bool>(output);
}

bool ReadColor(std::istream& input, sf::Color& color) {
    std::uint8_t channels[4] = {};
    input.read(reinterpret_cast<char*>(channels), sizeof(channels));
    if (!input)
        return false;
    color = sf::Color(channels[0], channels[1], channels[2], channels[3]);
    return true;
}

bool WriteString(std::ostream& output, const std::string& value) {
    if (value.empty() || value.size() > MaximumLiquidNameLength)
        return false;
    const std::uint32_t length = static_cast<std::uint32_t>(value.size());
    if (!WriteValue(output, length))
        return false;
    output.write(value.data(), static_cast<std::streamsize>(value.size()));
    return static_cast<bool>(output);
}

bool ReadString(std::istream& input, std::string& value) {
    std::uint32_t length = 0;
    if (!ReadValue(input, length) || length == 0 || length > MaximumLiquidNameLength)
        return false;
    value.resize(length);
    input.read(&value[0], static_cast<std::streamsize>(length));
    return static_cast<bool>(input);
}

bool ChooseStateFile(sf::RenderWindow& window, bool save, std::string& path) {
#ifdef _WIN32
    std::array<char, MAX_PATH> filename = {};
    OPENFILENAMEA dialog = {};
    dialog.lStructSize = sizeof(dialog);
    dialog.hwndOwner = window.getNativeHandle();
    dialog.lpstrFilter = "Liquid Simulator save (*.lsim)\0*.lsim\0All files (*.*)\0*.*\0";
    dialog.lpstrFile = filename.data();
    dialog.nMaxFile = static_cast<DWORD>(filename.size());
    dialog.lpstrDefExt = "lsim";
    dialog.Flags = OFN_PATHMUSTEXIST | (save ? OFN_OVERWRITEPROMPT : OFN_FILEMUSTEXIST);
    dialog.lpstrTitle = save ? "Save simulation" : "Load simulation";

    const BOOL chosen = save ? GetSaveFileNameA(&dialog) : GetOpenFileNameA(&dialog);
    if (!chosen) {
        if (CommDlgExtendedError() != 0)
            MessageBoxA(window.getNativeHandle(), "Unable to open the file dialog.",
                "Liquid Simulator", MB_OK | MB_ICONERROR);
        return false;
    }
    path = filename.data();
    return true;
#else
    (void)window;
    (void)save;
    path = "simulation.lsim";
    return true;
#endif
}

bool ChooseImageFile(sf::RenderWindow& window, std::filesystem::path& path) {
#ifdef _WIN32
    std::array<wchar_t, MAX_PATH> filename = {};
    OPENFILENAMEW dialog = {};
    dialog.lStructSize = sizeof(dialog);
    dialog.hwndOwner = window.getNativeHandle();
    dialog.lpstrFilter =
        L"Image files (*.png;*.jpg;*.jpeg;*.bmp;*.tga)\0*.png;*.jpg;*.jpeg;*.bmp;*.tga\0"
        L"All files (*.*)\0*.*\0";
    dialog.lpstrFile = filename.data();
    dialog.nMaxFile = static_cast<DWORD>(filename.size());
    dialog.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;
    dialog.lpstrTitle = L"Load image";

    if (!GetOpenFileNameW(&dialog)) {
        if (CommDlgExtendedError() != 0)
            MessageBoxA(window.getNativeHandle(), "Unable to open the image dialog.",
                "Liquid Simulator", MB_OK | MB_ICONERROR);
        return false;
    }
    path = filename.data();
    return true;
#else
    (void)window;
    path = "image.png";
    return true;
#endif
}

void ShowStateError(sf::RenderWindow& window, const char* message) {
#ifdef _WIN32
    MessageBoxA(window.getNativeHandle(), message, "Liquid Simulator", MB_OK | MB_ICONERROR);
#else
    (void)window;
    std::cerr << message << '\n';
#endif
}

struct ColorHistogramBin {
    std::uint64_t weight = 0;
    std::uint64_t red = 0;
    std::uint64_t green = 0;
    std::uint64_t blue = 0;
};

std::uint32_t ColorKey(sf::Color color) {
    return (static_cast<std::uint32_t>(color.r) << 24) |
        (static_cast<std::uint32_t>(color.g) << 16) |
        (static_cast<std::uint32_t>(color.b) << 8) |
        static_cast<std::uint32_t>(color.a);
}

struct QuantizationSample {
    sf::Color color;
    std::uint64_t weight;
};

struct ColorBox {
    std::vector<QuantizationSample> samples;
    std::uint64_t weight = 0;
};

unsigned int ColorComponent(sf::Color color, unsigned int channel) {
    switch (channel) {
    case 0: return color.r;
    case 1: return color.g;
    default: return color.b;
    }
}

void UpdateBoxWeight(ColorBox& box) {
    box.weight = 0;
    for (const QuantizationSample& sample : box.samples)
        box.weight += sample.weight;
}

std::vector<sf::Color> BuildPalette(std::vector<QuantizationSample> samples,
    std::size_t maximumColors) {
    if (samples.empty())
        return {};

    maximumColors = std::clamp(maximumColors, std::size_t(1), std::size_t(16));
    ColorBox firstBox;
    firstBox.samples = std::move(samples);
    UpdateBoxWeight(firstBox);
    std::vector<ColorBox> boxes;
    boxes.push_back(std::move(firstBox));

    while (boxes.size() < maximumColors) {
        std::size_t splitBox = boxes.size();
        unsigned int splitChannel = 0;
        long double bestScore = 0.0;

        for (std::size_t i = 0; i < boxes.size(); ++i) {
            const ColorBox& box = boxes[i];
            if (box.samples.size() < 2)
                continue;
            for (unsigned int channel = 0; channel < 3; ++channel) {
                unsigned int minimum = 255;
                unsigned int maximum = 0;
                for (const QuantizationSample& sample : box.samples) {
                    const unsigned int component = ColorComponent(sample.color, channel);
                    minimum = std::min(minimum, component);
                    maximum = std::max(maximum, component);
                }
                const long double score =
                    static_cast<long double>(maximum - minimum) * box.weight;
                if (score > bestScore) {
                    bestScore = score;
                    splitBox = i;
                    splitChannel = channel;
                }
            }
        }

        if (splitBox == boxes.size() || bestScore == 0.0)
            break;

        std::vector<QuantizationSample>& values = boxes[splitBox].samples;
        std::sort(values.begin(), values.end(),
            [splitChannel](const QuantizationSample& left, const QuantizationSample& right) {
                return ColorComponent(left.color, splitChannel) <
                    ColorComponent(right.color, splitChannel);
            });

        const std::uint64_t midpointWeight = (boxes[splitBox].weight + 1) / 2;
        std::uint64_t accumulatedWeight = 0;
        std::size_t splitIndex = 0;
        while (splitIndex + 1 < values.size() && accumulatedWeight < midpointWeight) {
            accumulatedWeight += values[splitIndex].weight;
            ++splitIndex;
        }

        ColorBox secondBox;
        secondBox.samples.assign(values.begin() + static_cast<std::ptrdiff_t>(splitIndex),
            values.end());
        values.erase(values.begin() + static_cast<std::ptrdiff_t>(splitIndex), values.end());
        UpdateBoxWeight(boxes[splitBox]);
        UpdateBoxWeight(secondBox);
        boxes.push_back(std::move(secondBox));
    }

    std::vector<sf::Color> palette;
    palette.reserve(boxes.size());
    for (const ColorBox& box : boxes) {
        std::uint64_t red = 0;
        std::uint64_t green = 0;
        std::uint64_t blue = 0;
        for (const QuantizationSample& sample : box.samples) {
            red += static_cast<std::uint64_t>(sample.color.r) * sample.weight;
            green += static_cast<std::uint64_t>(sample.color.g) * sample.weight;
            blue += static_cast<std::uint64_t>(sample.color.b) * sample.weight;
        }
        sf::Color color(
            static_cast<std::uint8_t>((red + box.weight / 2) / box.weight),
            static_cast<std::uint8_t>((green + box.weight / 2) / box.weight),
            static_cast<std::uint8_t>((blue + box.weight / 2) / box.weight));
        const unsigned int maximum = std::max({
            static_cast<unsigned int>(color.r),
            static_cast<unsigned int>(color.g),
            static_cast<unsigned int>(color.b)
        });
        if (maximum != 0) {
            color.r = static_cast<std::uint8_t>(
                (static_cast<unsigned int>(color.r) * 255 + maximum / 2) / maximum);
            color.g = static_cast<std::uint8_t>(
                (static_cast<unsigned int>(color.g) * 255 + maximum / 2) / maximum);
            color.b = static_cast<std::uint8_t>(
                (static_cast<unsigned int>(color.b) * 255 + maximum / 2) / maximum);
        }

        if (std::find(palette.begin(), palette.end(), color) == palette.end())
            palette.push_back(color);
    }
    return palette;
}

sf::Color NormalizeBrightness(sf::Color color) {
    const unsigned int maximum = std::max({
        static_cast<unsigned int>(color.r),
        static_cast<unsigned int>(color.g),
        static_cast<unsigned int>(color.b)
    });
    if (maximum == 0)
        return sf::Color::Black;
    return sf::Color(
        static_cast<std::uint8_t>((static_cast<unsigned int>(color.r) * 255 + maximum / 2) / maximum),
        static_cast<std::uint8_t>((static_cast<unsigned int>(color.g) * 255 + maximum / 2) / maximum),
        static_cast<std::uint8_t>((static_cast<unsigned int>(color.b) * 255 + maximum / 2) / maximum));
}
}

Main::Main(unsigned int width, unsigned int height, bool fullscreen)
    : map(width, height),
      texture(sf::Vector2u{width, height}),
      sprite(texture),
      framePixels(static_cast<std::size_t>(width) * height * 4)
    {
        const sf::VideoMode windowMode = fullscreen
            ? sf::VideoMode::getDesktopMode()
            : sf::VideoMode({width + width / 4, height});
        sf::RenderWindow window(
            windowMode,
            "Liquid Simulator",
            fullscreen ? sf::Style::None :
                sf::Style::Titlebar | sf::Style::Resize | sf::Style::Close,
            fullscreen ? sf::State::Fullscreen : sf::State::Windowed
        );
        window.setVerticalSyncEnabled(false);
        window.setFramerateLimit(0);
        UpdateCanvasView(window);
        panel.UpdateLayout(window);

        Loop(window, width, height);
}

Main::~Main() {}

void Main::UpdateCanvasView(sf::RenderWindow& window) {
    const sf::Vector2u windowSize = window.getSize();
    if (windowSize.x == 0 || windowSize.y == 0)
        return;

    constexpr float canvasViewportWidth = 0.8f;
    const float canvasWidth = static_cast<float>(windowSize.x) * canvasViewportWidth;
    const float canvasHeight = static_cast<float>(windowSize.y);
    const float scale = std::min(
        canvasWidth / static_cast<float>(map.GetWidth()),
        canvasHeight / static_cast<float>(map.GetHeight()));
    const sf::Vector2f viewSize(canvasWidth / scale, canvasHeight / scale);

    canvasView.setSize(viewSize);
    canvasView.setCenter({
        static_cast<float>(map.GetWidth()) / 2.0f,
        static_cast<float>(map.GetHeight()) / 2.0f
    });
    canvasView.setViewport(sf::FloatRect({0.0f, 0.0f},
        {canvasViewportWidth, 1.0f}));
}

bool Main::ScreenToMapPosition(sf::RenderWindow& window,
    sf::Vector2i screenPosition, sf::Vector2i& mapPosition) {
    const sf::Vector2u windowSize = window.getSize();
    if (screenPosition.x < 0 || screenPosition.y < 0 ||
        screenPosition.x >= static_cast<int>(windowSize.x) ||
        screenPosition.y >= static_cast<int>(windowSize.y) ||
        static_cast<float>(screenPosition.x) >= static_cast<float>(windowSize.x) * 0.8f)
        return false;

    const sf::Vector2f position = window.mapPixelToCoords(screenPosition, canvasView);
    if (position.x < 0.0f || position.y < 0.0f ||
        position.x >= static_cast<float>(map.GetWidth()) ||
        position.y >= static_cast<float>(map.GetHeight()))
        return false;

    mapPosition = {static_cast<int>(position.x), static_cast<int>(position.y)};
    return true;
}

void Main::NextFrame(sf::RenderWindow& window) {
    const auto& pixels = map.GetPixelsReadOnly();
    const auto& liquids = panel.GetLiquids();
    std::vector<double> totals(liquids.size(), 0.0);
    std::unordered_map<std::uint32_t, std::vector<std::size_t>> liquidIndices;
    if (liquids.size() > 4) {
        liquidIndices.reserve(liquids.size());
        for (std::size_t i = 0; i < liquids.size(); ++i)
            liquidIndices[ColorKey(liquids[i].color)].push_back(i);
    }
    const double maxRenderingAmount = panel.GetMaxRenderingAmount();

    #pragma omp parallel
    {
        std::vector<double> threadTotals(liquids.size(), 0.0);
        #pragma omp for schedule(static)
        for (int y = 0; y < static_cast<int>(pixels.size()); y++) {
            const auto& row = pixels[y];
            std::size_t idx = static_cast<std::size_t>(y) * row.size() * 4;
            for (const auto& pixel : row) {
                sf::Color color = pixel.isWall() ? sf::Color(110, 110, 110) : pixel.GetColor();
                double intensity = pixel.isWall() ? 1.0 : pixel.GetAmount() / maxRenderingAmount;
                if (intensity < 0.0) intensity = 0.0;
                if (intensity > 1.0) intensity = 1.0;
                framePixels[idx++] = color.r;
                framePixels[idx++] = color.g;
                framePixels[idx++] = color.b;
                framePixels[idx++] = static_cast<std::uint8_t>(intensity * 255.0);

                if (!pixel.isWall()) {
                    if (liquids.size() <= 4) {
                        for (std::size_t liquidIndex = 0;
                            liquidIndex < liquids.size(); ++liquidIndex) {
                            if (pixel.GetColor() == liquids[liquidIndex].color)
                                threadTotals[liquidIndex] += pixel.GetAmount();
                        }
                    } else {
                        const auto found = liquidIndices.find(ColorKey(pixel.GetColor()));
                        if (found != liquidIndices.end()) {
                            const double amount = pixel.GetAmount();
                            for (std::size_t liquidIndex : found->second)
                                threadTotals[liquidIndex] += amount;
                        }
                    }
                }
            }
        }

        #pragma omp critical
        {
        for (std::size_t i = 0; i < totals.size(); ++i)
            totals[i] += threadTotals[i];
        }
    }

    texture.update(framePixels.data());
    window.setView(canvasView);
    window.draw(sprite);

    panel.SetLiquidTotals(liquids, totals);
}

void Main::Event(sf::RenderWindow&window, bool& isDragging) {
    while (auto event = window.pollEvent()) {
        const sf::Vector2i mousePosition = sf::Mouse::getPosition(window);
        panel.HandleEvent(*event, mousePosition);

        if (event->is<sf::Event::Closed>()) {
            window.close();
        }

        if (event->is<sf::Event::Resized>()) {
            UpdateCanvasView(window);
            panel.UpdateLayout(window);
        }

        if (event->is<sf::Event::MouseButtonPressed>()) {
            auto e = event->getIf<sf::Event::MouseButtonPressed>();
            if (e && e->button == sf::Mouse::Button::Left &&
                !panel.IsInside(e->position.x)) {
                if (panel.GetToolMode() == BrushType::Emitter) {
                    pendingEmitterPlacement = ScreenToMapPosition(
                        window, e->position, pendingEmitterPosition);
                    isDragging = false;
                } else {
                    isDragging = true;
                }
            }
        }

        if (event->is<sf::Event::MouseButtonReleased>()) {
            auto e = event->getIf<sf::Event::MouseButtonReleased>();
            if (e && e->button == sf::Mouse::Button::Left) {
                isDragging = false;
            }
        }
    }
}

void Main::ApplyEmitter(const Emitter& emitter, double amount,
    unsigned int width, unsigned int height) {
    const int x = emitter.GetX();
    const int y = emitter.GetY();
    if (x < 0 || x >= static_cast<int>(width) ||
        y < 0 || y >= static_cast<int>(height))
        return;

    Pixel& pixel = map.GetPixels()[y][x];
    pixel.SetWall(false);
    pixel.SetColor(emitter.GetColor());
    if (emitter.GetAdditional()) {
        if (pixel.GetAmount() <= 0.0)
            pixel.ClearDirection();
        pixel.SetAmount(pixel.GetAmount() + amount);
    } else {
        pixel.SetAmount(amount);
        pixel.ClearDirection();
    }
}

void Main::UpdateEmitters(double deltaTime, unsigned int width, unsigned int height) {
    for (Emitter& emitter : emitters) {
        const double amount = emitter.Emit(deltaTime);
        if (amount > 0.0)
            ApplyEmitter(emitter, amount, width, height);
    }
}

void Main::ClearRequestedPixels() {
    const bool clearAll = panel.ConsumeClearAll();
    const bool clearSelected = panel.ConsumeClearSelected();
    if (!clearAll && !clearSelected)
        return;
    auto& pixels = map.GetPixels();
    if (clearAll) {
        for (auto& row : pixels) {
            for (Pixel& pixel : row)
                pixel = Pixel();
        }
    }
    if (clearSelected) {
        const sf::Color selectedColor = panel.GetSelectedLiquidColor();
        for (auto& row : pixels) {
            for (Pixel& pixel : row) {
                if (!pixel.isWall() && pixel.GetColor() == selectedColor)
                    pixel.SetAmount(0.0);
            }
        }
    }
}

void Main::SaveMap(sf::RenderWindow& window) {
    std::string path;
    if (!ChooseStateFile(window, true, path))
        return;

    std::ofstream output(path, std::ios::binary | std::ios::trunc);
    if (!output) {
        ShowStateError(window, "Unable to create the save file.");
        return;
    }

    const std::uint32_t width = static_cast<std::uint32_t>(map.GetWidth());
    const std::uint32_t height = static_cast<std::uint32_t>(map.GetHeight());
    const std::vector<LiquidDefinition>& liquids = panel.GetLiquids();
    const std::uint32_t liquidCount = static_cast<std::uint32_t>(liquids.size());
    const std::uint32_t selectedLiquid =
        static_cast<std::uint32_t>(panel.GetSelectedLiquidIndex());
    const std::uint8_t isPlaying = panel.IsPlaying() ? 1 : 0;

    bool written = liquidCount > 0 && liquidCount <= MaximumLiquidCount &&
        selectedLiquid < liquidCount && emitters.size() <= MaximumEmitterCount;
    output.write(SaveMagic, sizeof(SaveMagic) - 1);
    written = written && WriteValue(output, SaveVersion) &&
        WriteValue(output, width) && WriteValue(output, height) &&
        WriteValue(output, liquidCount) && WriteValue(output, selectedLiquid) &&
        WriteValue(output, isPlaying) && WriteValue(output, frameNumber);

    for (const LiquidDefinition& liquid : liquids)
        written = written && WriteString(output, liquid.name) &&
            WriteColor(output, liquid.color);

    const auto& pixels = map.GetPixelsReadOnly();
    for (const auto& row : pixels) {
        for (const Pixel& pixel : row) {
            const double amount = pixel.GetAmount();
            const std::uint8_t isWall = pixel.isWall() ? 1 : 0;
            written = written && WriteValue(output, amount) &&
                WriteColor(output, pixel.GetColor()) && WriteValue(output, isWall) &&
                WriteValue(output, pixel.GetDirection()) &&
                WriteValue(output, static_cast<std::uint8_t>(pixel.HasDirection()));
        }
    }

    const std::uint32_t emitterCount = static_cast<std::uint32_t>(emitters.size());
    written = written && WriteValue(output, emitterCount);
    for (const Emitter& emitter : emitters) {
        const std::int32_t x = emitter.GetX();
        const std::int32_t y = emitter.GetY();
        const std::uint8_t additional = emitter.GetAdditional() ? 1 : 0;
        written = written && WriteValue(output, x) && WriteValue(output, y) &&
            WriteColor(output, emitter.GetColor()) && WriteValue(output, emitter.GetAmount()) &&
            WriteValue(output, emitter.GetInterval()) && WriteValue(output, emitter.GetElapsed()) &&
            WriteValue(output, additional);
    }

    output.flush();
    if (!written || !output) {
        ShowStateError(window, "Unable to write the complete save file.");
        return;
    }
}

void Main::LoadMap(sf::RenderWindow& window) {
    std::string path;
    if (!ChooseStateFile(window, false, path))
        return;

    std::ifstream input(path, std::ios::binary);
    if (!input) {
        ShowStateError(window, "Unable to open the save file.");
        return;
    }

    char magic[sizeof(SaveMagic) - 1] = {};
    input.read(magic, sizeof(magic));
    std::uint32_t version = 0;
    std::uint32_t width = 0;
    std::uint32_t height = 0;
    std::uint32_t liquidCount = 0;
    std::uint32_t selectedLiquid = 0;
    std::uint8_t isPlaying = 0;
    std::uint64_t savedFrameNumber = 0;
    if (!input || std::string(magic, sizeof(magic)) != SaveMagic ||
        !ReadValue(input, version) || (version < 1 || version > SaveVersion) ||
        !ReadValue(input, width) || !ReadValue(input, height) ||
        !ReadValue(input, liquidCount) || !ReadValue(input, selectedLiquid) ||
        !ReadValue(input, isPlaying) || !ReadValue(input, savedFrameNumber) ||
        width != static_cast<std::uint32_t>(map.GetWidth()) ||
        height != static_cast<std::uint32_t>(map.GetHeight()) ||
        liquidCount == 0 || liquidCount > MaximumLiquidCount ||
        selectedLiquid >= liquidCount || isPlaying > 1) {
        ShowStateError(window, "The selected file is invalid or has incompatible dimensions.");
        return;
    }

    std::vector<LiquidDefinition> loadedLiquids;
    loadedLiquids.reserve(liquidCount);
    for (std::uint32_t i = 0; i < liquidCount; ++i) {
        LiquidDefinition liquid;
        if (!ReadString(input, liquid.name) || !ReadColor(input, liquid.color)) {
            ShowStateError(window, "The selected save file is incomplete or invalid.");
            return;
        }
        loadedLiquids.push_back(std::move(liquid));
    }

    std::vector<std::vector<Pixel>> loadedPixels(
        height, std::vector<Pixel>(width));
    for (auto& row : loadedPixels) {
        for (Pixel& pixel : row) {
            double amount = 0.0;
            sf::Color color;
            std::uint8_t isWall = 0;
            double direction = 0.0;
            std::uint8_t hasDirection = 0;
            if (!ReadValue(input, amount) || !ReadColor(input, color) ||
                !ReadValue(input, isWall) ||
                (version >= 2 && !ReadValue(input, direction)) ||
                (version >= 3 && !ReadValue(input, hasDirection)) ||
                !std::isfinite(amount) || !std::isfinite(direction) ||
                amount < 0.0 || isWall > 1 || hasDirection > 1 ||
                (isWall != 0 && amount != 0.0)) {
                ShowStateError(window, "The selected save file contains invalid pixel data.");
                return;
            }
            pixel.SetColor(color);
            pixel.SetAmount(amount);
            if ((version >= 3 && hasDirection != 0) ||
                (version == 2 && direction != 0.0)) {
                pixel.SetDirection(direction);
            } else {
                pixel.ClearDirection();
            }
            pixel.SetWall(isWall != 0);
        }
    }

    std::uint32_t emitterCount = 0;
    if (!ReadValue(input, emitterCount) || emitterCount > MaximumEmitterCount) {
        ShowStateError(window, "The selected save file contains an invalid emitter count.");
        return;
    }

    std::vector<Emitter> loadedEmitters;
    loadedEmitters.reserve(emitterCount);
    for (std::uint32_t i = 0; i < emitterCount; ++i) {
        std::int32_t x = 0;
        std::int32_t y = 0;
        sf::Color color;
        double amount = 0.0;
        double interval = 0.0;
        double elapsed = 0.0;
        std::uint8_t additional = 0;
        if (!ReadValue(input, x) || !ReadValue(input, y) ||
            !ReadColor(input, color) || !ReadValue(input, amount) ||
            !ReadValue(input, interval) || !ReadValue(input, elapsed) ||
            !ReadValue(input, additional) || x < 0 || y < 0 ||
            x >= static_cast<std::int32_t>(width) ||
            y >= static_cast<std::int32_t>(height) ||
            !std::isfinite(amount) || amount <= 0.0 ||
            !std::isfinite(interval) || interval <= 0.0 ||
            !std::isfinite(elapsed) || elapsed < 0.0 || additional > 1) {
            ShowStateError(window, "The selected save file contains invalid emitter data.");
            return;
        }
        loadedEmitters.emplace_back(x, y, color, amount, interval,
            additional != 0, elapsed);
    }

    if (input.peek() != std::char_traits<char>::eof()) {
        ShowStateError(window, "The selected save file contains unexpected trailing data.");
        return;
    }

    map.GetPixels() = std::move(loadedPixels);
    emitters = std::move(loadedEmitters);
    panel.SetLiquids(std::move(loadedLiquids), selectedLiquid);
    panel.SetPlaying(isPlaying != 0);
    frameNumber = savedFrameNumber;
    pendingEmitterPlacement = false;
}

void Main::ImportImage(sf::RenderWindow& window) {
    std::filesystem::path path;
    if (!ChooseImageFile(window, path))
        return;

    sf::Image image;
    if (!image.loadFromFile(path)) {
        ShowStateError(window, "Unable to load the selected image.");
        return;
    }

    const sf::Vector2u sourceSize = image.getSize();
    const unsigned int mapWidth = static_cast<unsigned int>(map.GetWidth());
    const unsigned int mapHeight = static_cast<unsigned int>(map.GetHeight());
    if (sourceSize.x == 0 || sourceSize.y == 0 || mapWidth == 0 || mapHeight == 0) {
        ShowStateError(window, "The selected image or simulation map is empty.");
        return;
    }

    const double scale = std::min(
        static_cast<double>(mapWidth) / sourceSize.x,
        static_cast<double>(mapHeight) / sourceSize.y);
    const unsigned int scaledWidth = std::max(1U, std::min(mapWidth,
        static_cast<unsigned int>(std::lround(sourceSize.x * scale))));
    const unsigned int scaledHeight = std::max(1U, std::min(mapHeight,
        static_cast<unsigned int>(std::lround(sourceSize.y * scale))));
    const unsigned int offsetX = (mapWidth - scaledWidth) / 2;
    const unsigned int offsetY = (mapHeight - scaledHeight) / 2;

    std::vector<sf::Color> raster(
        static_cast<std::size_t>(mapWidth) * mapHeight, sf::Color::Transparent);
    for (unsigned int y = 0; y < scaledHeight; ++y) {
        const std::uint64_t sourceYPosition =
            (static_cast<std::uint64_t>(y) * 2 + 1) * sourceSize.y;
        const unsigned int sourceY = std::min(sourceSize.y - 1,
            static_cast<unsigned int>(sourceYPosition / (static_cast<std::uint64_t>(scaledHeight) * 2)));
        for (unsigned int x = 0; x < scaledWidth; ++x) {
            const std::uint64_t sourceXPosition =
                (static_cast<std::uint64_t>(x) * 2 + 1) * sourceSize.x;
            const unsigned int sourceX = std::min(sourceSize.x - 1,
                static_cast<unsigned int>(sourceXPosition / (static_cast<std::uint64_t>(scaledWidth) * 2)));
            raster[static_cast<std::size_t>(y + offsetY) * mapWidth + x + offsetX] =
                image.getPixel({sourceX, sourceY});
        }
    }

    constexpr std::size_t histogramSize = 32 * 32 * 32;
    std::vector<ColorHistogramBin> histogram(histogramSize);
    for (const sf::Color pixel : raster) {
        if (pixel.a == 0)
            continue;
        const sf::Color normalized = NormalizeBrightness(pixel);
        const std::size_t binIndex =
            static_cast<std::size_t>(normalized.r >> 3) * 1024 +
            static_cast<std::size_t>(normalized.g >> 3) * 32 +
            static_cast<std::size_t>(normalized.b >> 3);
        ColorHistogramBin& bin = histogram[binIndex];
        bin.weight += pixel.a;
        bin.red += static_cast<std::uint64_t>(normalized.r) * pixel.a;
        bin.green += static_cast<std::uint64_t>(normalized.g) * pixel.a;
        bin.blue += static_cast<std::uint64_t>(normalized.b) * pixel.a;
    }

    std::vector<QuantizationSample> samples;
    samples.reserve(histogramSize);
    for (const ColorHistogramBin& bin : histogram) {
        if (bin.weight == 0)
            continue;
        samples.push_back({
            sf::Color(
                static_cast<std::uint8_t>((bin.red + bin.weight / 2) / bin.weight),
                static_cast<std::uint8_t>((bin.green + bin.weight / 2) / bin.weight),
                static_cast<std::uint8_t>((bin.blue + bin.weight / 2) / bin.weight)),
            bin.weight
        });
    }

    std::vector<sf::Color> palette = BuildPalette(
        std::move(samples), static_cast<std::size_t>(panel.GetImageColorLimit()));
    if (palette.empty()) {
        ShowStateError(window, "The selected image has no visible pixels to import.");
        return;
    }

    std::vector<LiquidDefinition> liquids;
    liquids.reserve(palette.size());
    for (std::size_t i = 0; i < palette.size(); ++i)
        liquids.push_back({"Image color " + std::to_string(i + 1), palette[i]});

    auto& importedPixels = map.GetPixels();
    const double maximumAmount = panel.GetMaxRenderingAmount();
    for (unsigned int y = 0; y < mapHeight; ++y) {
        for (unsigned int x = 0; x < mapWidth; ++x) {
            Pixel& pixel = importedPixels[y][x];
            pixel = Pixel();
            const sf::Color source = raster[static_cast<std::size_t>(y) * mapWidth + x];
            if (source.a == 0)
                continue;

            const sf::Color normalized = NormalizeBrightness(source);
            std::size_t nearestColor = 0;
            unsigned int nearestDistance = std::numeric_limits<unsigned int>::max();
            for (std::size_t i = 0; i < palette.size(); ++i) {
                const int red = static_cast<int>(normalized.r) - palette[i].r;
                const int green = static_cast<int>(normalized.g) - palette[i].g;
                const int blue = static_cast<int>(normalized.b) - palette[i].b;
                const unsigned int distance = static_cast<unsigned int>(
                    red * red + green * green + blue * blue);
                if (distance < nearestDistance) {
                    nearestColor = i;
                    nearestDistance = distance;
                }
            }

            const unsigned int brightness = std::max({
                static_cast<unsigned int>(source.r),
                static_cast<unsigned int>(source.g),
                static_cast<unsigned int>(source.b)
            });
            const double opacity = static_cast<double>(source.a) / 255.0;
            const double intensity = static_cast<double>(brightness) / 255.0 * opacity;
            pixel.SetColor(palette[nearestColor]);
            pixel.SetAmount(intensity * maximumAmount);
        }
    }

    emitters.clear();
    pendingEmitterPlacement = false;
    panel.SetLiquids(std::move(liquids), 0);
}

void Main::Loop(sf::RenderWindow& window, unsigned int width, unsigned int height) {
    bool isDragging = false;
    sf::Vector2i previewCenter(static_cast<int>(width / 2), static_cast<int>(height / 2));

    sf::Clock clock;
    int frameCount = 0;
    float timer = 0.0f;

    while (window.isOpen()) {
        Event(window, isDragging);
        const bool saveRequested = panel.ConsumeSaveRequest();
        const bool loadRequested = panel.ConsumeLoadRequest();
        const bool imageLoadRequested = panel.ConsumeImageLoadRequest();
        if (saveRequested)
            SaveMap(window);
        if (loadRequested)
            LoadMap(window);
        if (imageLoadRequested)
            ImportImage(window);
        if (saveRequested || loadRequested || imageLoadRequested)
            clock.restart();

        float deltaTime = clock.restart().asSeconds();
        timer += deltaTime;
        frameCount++;
        ++frameNumber;

        window.clear(sf::Color::Black);

        if (timer >= 1.0f) {
            int fps = frameCount;
            window.setTitle("Liquid Simulator - FPS: " + std::to_string(fps) +
                (map.IsUsingCuda() ? " - CUDA" : " - CPU"));

            frameCount = 0;
            timer = 0.0f;
        }

        ClearRequestedPixels();
        if (panel.ConsumeClearEmitters()) {
            emitters.clear();
            pendingEmitterPlacement = false;
        }

        if (pendingEmitterPlacement) {
            if (pendingEmitterPosition.x >= 0 &&
                pendingEmitterPosition.x < static_cast<int>(width) &&
                pendingEmitterPosition.y >= 0 &&
                pendingEmitterPosition.y < static_cast<int>(height)) {
                emitters.emplace_back(
                    pendingEmitterPosition.x,
                    pendingEmitterPosition.y,
                    panel.GetSelectedLiquidColor(),
                    panel.GetEmitterAmount(),
                    panel.GetEmitterInterval(),
                    panel.IsEmitterAdditional()
                );
            }
            pendingEmitterPlacement = false;
        }

        const sf::Vector2i screenPosition = sf::Mouse::getPosition(window);
        sf::Vector2i mapPosition;
        if (ScreenToMapPosition(window, screenPosition, mapPosition)) {
            previewCenter = mapPosition;
            const Pixel& hoveredPixel = map.GetPixelsReadOnly()[mapPosition.y][mapPosition.x];
            panel.SetPixelAmount(hoveredPixel.GetAmount(), hoveredPixel.isWall(),
                hoveredPixel.GetColor());
        } else {
            panel.SetPixelAmount(0.0, false, sf::Color::White);
        }
        const bool advanceFrame = panel.ConsumeFrameAdvance();
        if (panel.IsPlaying()) {
            simulationUpdateAccumulator += panel.GetSpeedMultiplier();
            unsigned int simulationSteps = 0;
            while (simulationUpdateAccumulator >= 1.0) {
                simulationUpdateAccumulator -= 1.0;
                ++simulationSteps;
            }
            if (simulationSteps > 0)
                map.Update(panel.GetDirectionalBlend(), simulationSteps);
            UpdateEmitters(deltaTime, width, height);
        } else if (advanceFrame) {
            map.Update(panel.GetDirectionalBlend());
            UpdateEmitters(1.0 / 60.0, width, height);
        }

        if (isDragging && !panel.IsInside(screenPosition.x) &&
            ScreenToMapPosition(window, screenPosition, mapPosition)) {
            brush.RefreshInfos(panel.GetBrushAmount(), panel.GetSelectedLiquidColor(),
                panel.GetToolMode(), panel.GetBrushSize(), panel.GetBrushShape());
            brush.Apply(map, mapPosition.x, mapPosition.y, panel.GetCustomBrushPattern());
        }
        NextFrame(window);
        panel.Draw(window, texture, previewCenter);
        window.display();
    }
}