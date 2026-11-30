#include "Main.hpp"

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

    std::vector<std::pair<std::string, double>> liquidTotals;
    liquidTotals.reserve(liquids.size());
    for (std::size_t i = 0; i < liquids.size(); ++i)
        liquidTotals.emplace_back(liquids[i].name, totals[i]);
    panel.SetLiquidTotals(liquidTotals);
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
            if (e && e->button == sf::Mouse::Button::Left && !panel.IsInside(mousePosition.x)) {
                isDragging = true;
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
                pixel.SetWall(false);
                pixel.SetColor(selectedColor);
                if (panel.IsEmitterAdditional())
                    pixel.SetAmount(pixel.GetAmount() + panel.GetEmitterAmount());
                else
                    pixel.SetAmount(panel.GetEmitterAmount());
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

void Main::Loop(sf::RenderWindow& window, unsigned int width, unsigned int height) {
    bool isDragging = false;

    sf::Clock clock;
    int frameCount = 0;
    float timer = 0.0f;

    while (window.isOpen()) {
        Event(window, isDragging);

        float deltaTime = clock.restart().asSeconds();
        timer += deltaTime;
        emitterElapsed += deltaTime;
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
        const sf::Vector2i pos = sf::Mouse::getPosition(window);
        if (pos.x >= 0 && pos.x < static_cast<int>(width) &&
            pos.y >= 0 && pos.y < static_cast<int>(height)) {
            const Pixel& hoveredPixel = map.GetPixels()[pos.y][pos.x];
            panel.SetPixelAmount(hoveredPixel.GetAmount(), hoveredPixel.isWall());
        } else {
            panel.SetPixelAmount(0.0, false);
        }
        if (panel.IsPlaying()) {
            const int speedMultiplier = panel.GetSpeedMultiplier();
            if (speedMultiplier == 0) {
                if (frameNumber % 4 == 0)
                    map.Update();
            } else {
                for (int update = 0; update < speedMultiplier; ++update)
                    map.Update();
            }
        }

        if (isDragging && !panel.IsInside(pos.x) &&
            pos.x >= 0 && pos.x < static_cast<int>(width) &&
            pos.y >= 0 && pos.y < static_cast<int>(height)) {
            const Panel::ToolMode mode = panel.GetToolMode();
            if (mode == Panel::ToolMode::CreateEmitter) {
                if (emitterElapsed >= panel.GetEmitterInterval()) {
                    ApplyBrush(pos.x, pos.y, width, height);
                    emitterElapsed = 0.0;
                }
            } else {
                ApplyBrush(pos.x, pos.y, width, height);
            }
        }
        NextFrame(window);
        panel.Draw(window);
        window.display();
    }
}