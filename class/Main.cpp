#include "Main.hpp"
#include <array>
#include <cmath>
#include <fstream>
#include <iostream>
#include <string>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <commdlg.h>
#endif

namespace {
constexpr char SaveMagic[] = "LSIMAP01";
constexpr std::uint32_t SaveVersion = 1;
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

void ShowStateError(sf::RenderWindow& window, const char* message) {
#ifdef _WIN32
    MessageBoxA(window.getNativeHandle(), message, "Liquid Simulator", MB_OK | MB_ICONERROR);
#else
    (void)window;
    std::cerr << message << '\n';
#endif
}
}

Main::Main(unsigned int width, unsigned int height)
    : map(width, height),
      texture(sf::Vector2u{width, height}),
      sprite(texture),
      framePixels(static_cast<std::size_t>(width) * height * 4)
    {
        int panelWidth = width /4;
        sf::RenderWindow window(
            sf::VideoMode({width + panelWidth, height}),
            "Liquid Simulator",
            sf::State::Windowed
        );
        window.setVerticalSyncEnabled(false);
        window.setFramerateLimit(0);
        panel.UpdateLayout(window);

        Loop(window, width, height);
}

Main::~Main() {}

void Main::NextFrame(sf::RenderWindow& window) {
    const auto& pixels = map.GetPixels();
    const auto& liquids = panel.GetLiquids();
    std::vector<double> totals(liquids.size(), 0.0);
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
                    for (std::size_t liquidIndex = 0; liquidIndex < liquids.size(); ++liquidIndex) {
                        if (pixel.GetColor() == liquids[liquidIndex].color)
                            threadTotals[liquidIndex] += pixel.GetAmount();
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

        if (event->is<sf::Event::Resized>())
            panel.UpdateLayout(window);

        if (event->is<sf::Event::MouseButtonPressed>()) {
            auto e = event->getIf<sf::Event::MouseButtonPressed>();
            if (e && e->button == sf::Mouse::Button::Left &&
                !panel.IsInside(e->position.x)) {
                if (panel.GetToolMode() == Panel::ToolMode::CreateEmitter) {
                    pendingEmitterPosition = e->position;
                    pendingEmitterPlacement = true;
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

void Main::ApplyEmitter(const EmitterSource& emitter, unsigned int width, unsigned int height) {
    if (emitter.x < 0 || emitter.x >= static_cast<int>(width) ||
        emitter.y < 0 || emitter.y >= static_cast<int>(height))
        return;

    Pixel& pixel = map.GetPixels()[emitter.y][emitter.x];
    pixel.SetWall(false);
    pixel.SetColor(emitter.color);
    if (emitter.additional)
        pixel.SetAmount(pixel.GetAmount() + emitter.amount);
    else
        pixel.SetAmount(emitter.amount);
}

void Main::UpdateEmitters(double deltaTime, unsigned int width, unsigned int height) {
    for (EmitterSource& emitter : emitters) {
        emitter.elapsed += deltaTime;
        if (emitter.elapsed < emitter.interval)
            continue;

        const double emissionCount = std::floor(emitter.elapsed / emitter.interval);
        emitter.elapsed = std::fmod(emitter.elapsed, emitter.interval);
        if (emitter.additional) {
            EmitterSource emission = emitter;
            emission.amount *= emissionCount;
            ApplyEmitter(emission, width, height);
        } else {
            ApplyEmitter(emitter, width, height);
        }
    }
}

void Main::ApplyBrush(int centerX, int centerY, unsigned int width, unsigned int height) {
    const int brushSize = panel.GetBrushSize();
    const int firstOffset = -(brushSize - 1) / 2;
    const int lastOffset = brushSize / 2;
    const int radius = brushSize / 2;
    const sf::Color selectedColor = panel.GetSelectedLiquidColor();
    const Panel::ToolMode mode = panel.GetToolMode();

    for (int offsetY = firstOffset; offsetY <= lastOffset; ++offsetY) {
        for (int offsetX = firstOffset; offsetX <= lastOffset; ++offsetX) {
            if (panel.IsCircleBrush() && offsetX * offsetX + offsetY * offsetY > radius * radius)
                continue;
            const int x = centerX + offsetX;
            const int y = centerY + offsetY;
            if (x < 0 || x >= static_cast<int>(width) || y < 0 || y >= static_cast<int>(height))
                continue;

            Pixel& pixel = map.GetPixels()[y][x];
            switch (mode) {
            case Panel::ToolMode::CreateLiquid:
                pixel.SetWall(false);
                pixel.SetColor(selectedColor);
                pixel.SetAmount(panel.GetBrushAmount());
                break;
            case Panel::ToolMode::RemoveLiquid:
                pixel.SetAmount(0.0);
                pixel.SetWall(false);
                break;
            case Panel::ToolMode::CreateWall:
                pixel.SetWall(true);
                pixel.SetColor(sf::Color(110, 110, 110));
                break;
            case Panel::ToolMode::CreateEmitter:
                break;
            }
        }
    }
}

void Main::ClearRequestedPixels() {
    auto& pixels = map.GetPixels();
    if (panel.ConsumeClearAll()) {
        for (auto& row : pixels) {
            for (Pixel& pixel : row)
                pixel = Pixel();
        }
    }
    if (panel.ConsumeClearSelected()) {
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

    const auto& pixels = map.GetPixels();
    for (const auto& row : pixels) {
        for (const Pixel& pixel : row) {
            const double amount = pixel.GetAmount();
            const std::uint8_t isWall = pixel.isWall() ? 1 : 0;
            written = written && WriteValue(output, amount) &&
                WriteColor(output, pixel.GetColor()) && WriteValue(output, isWall);
        }
    }

    const std::uint32_t emitterCount = static_cast<std::uint32_t>(emitters.size());
    written = written && WriteValue(output, emitterCount);
    for (const EmitterSource& emitter : emitters) {
        const std::int32_t x = emitter.x;
        const std::int32_t y = emitter.y;
        const std::uint8_t additional = emitter.additional ? 1 : 0;
        written = written && WriteValue(output, x) && WriteValue(output, y) &&
            WriteColor(output, emitter.color) && WriteValue(output, emitter.amount) &&
            WriteValue(output, emitter.interval) && WriteValue(output, emitter.elapsed) &&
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
        !ReadValue(input, version) || version != SaveVersion ||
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
            if (!ReadValue(input, amount) || !ReadColor(input, color) ||
                !ReadValue(input, isWall) || !std::isfinite(amount) ||
                amount < 0.0 || isWall > 1 || (isWall != 0 && amount != 0.0)) {
                ShowStateError(window, "The selected save file contains invalid pixel data.");
                return;
            }
            pixel.SetColor(color);
            pixel.SetAmount(amount);
            pixel.SetWall(isWall != 0);
        }
    }

    std::uint32_t emitterCount = 0;
    if (!ReadValue(input, emitterCount) || emitterCount > MaximumEmitterCount) {
        ShowStateError(window, "The selected save file contains an invalid emitter count.");
        return;
    }

    std::vector<EmitterSource> loadedEmitters;
    loadedEmitters.reserve(emitterCount);
    for (std::uint32_t i = 0; i < emitterCount; ++i) {
        EmitterSource emitter{};
        std::int32_t x = 0;
        std::int32_t y = 0;
        std::uint8_t additional = 0;
        if (!ReadValue(input, x) || !ReadValue(input, y) ||
            !ReadColor(input, emitter.color) || !ReadValue(input, emitter.amount) ||
            !ReadValue(input, emitter.interval) || !ReadValue(input, emitter.elapsed) ||
            !ReadValue(input, additional) || x < 0 || y < 0 ||
            x >= static_cast<std::int32_t>(width) ||
            y >= static_cast<std::int32_t>(height) ||
            !std::isfinite(emitter.amount) || emitter.amount <= 0.0 ||
            !std::isfinite(emitter.interval) || emitter.interval <= 0.0 ||
            !std::isfinite(emitter.elapsed) || emitter.elapsed < 0.0 || additional > 1) {
            ShowStateError(window, "The selected save file contains invalid emitter data.");
            return;
        }
        emitter.x = x;
        emitter.y = y;
        emitter.additional = additional != 0;
        loadedEmitters.push_back(emitter);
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

void Main::Loop(sf::RenderWindow& window, unsigned int width, unsigned int height) {
    bool isDragging = false;

    sf::Clock clock;
    int frameCount = 0;
    float timer = 0.0f;

    while (window.isOpen()) {
        Event(window, isDragging);
        const bool saveRequested = panel.ConsumeSaveRequest();
        const bool loadRequested = panel.ConsumeLoadRequest();
        if (saveRequested)
            SaveMap(window);
        if (loadRequested)
            LoadMap(window);
        if (saveRequested || loadRequested)
            clock.restart();

        float deltaTime = clock.restart().asSeconds();
        timer += deltaTime;
        frameCount++;
        ++frameNumber;

        window.clear(sf::Color::Black);

        if (timer >= 1.0f) {
            int fps = frameCount;
            window.setTitle("Liquid Simulator - FPS: " + std::to_string(fps));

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
                emitters.push_back({
                    pendingEmitterPosition.x,
                    pendingEmitterPosition.y,
                    panel.GetSelectedLiquidColor(),
                    panel.GetEmitterAmount(),
                    panel.GetEmitterInterval(),
                    0.0,
                    panel.IsEmitterAdditional()
                });
            }
            pendingEmitterPlacement = false;
        }

        const sf::Vector2i pos = sf::Mouse::getPosition(window);
        if (pos.x >= 0 && pos.x < static_cast<int>(width) &&
            pos.y >= 0 && pos.y < static_cast<int>(height)) {
            const Pixel& hoveredPixel = map.GetPixels()[pos.y][pos.x];
            panel.SetPixelAmount(hoveredPixel.GetAmount(), hoveredPixel.isWall(),
                hoveredPixel.GetColor());
        } else {
            panel.SetPixelAmount(0.0, false, sf::Color::White);
        }
        const bool advanceFrame = panel.ConsumeFrameAdvance();
        if (panel.IsPlaying()) {
            const int speedMultiplier = panel.GetSpeedMultiplier();
            if (speedMultiplier == 0) {
                if (frameNumber % 4 == 0)
                    map.Update();
            } else {
                for (int update = 0; update < speedMultiplier; ++update)
                    map.Update();
            }
            UpdateEmitters(deltaTime, width, height);
        } else if (advanceFrame) {
            map.Update();
            UpdateEmitters(1.0 / 60.0, width, height);
        }

        if (isDragging && !panel.IsInside(pos.x) &&
            pos.x >= 0 && pos.x < static_cast<int>(width) &&
            pos.y >= 0 && pos.y < static_cast<int>(height)) {
            ApplyBrush(pos.x, pos.y, width, height);
        }
        NextFrame(window);
        panel.Draw(window);
        window.display();
    }
}