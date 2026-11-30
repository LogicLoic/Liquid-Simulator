#include "Main.hpp"
#include <iostream>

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

    #pragma omp parallel for schedule(static)
    for (int y = 0; y < static_cast<int>(pixels.size()); y++) {
        const auto& row = pixels[y];
        std::size_t idx = static_cast<std::size_t>(y) * row.size() * 4;
        for (const auto& pixel : row) {
            sf::Color color = pixel.GetColor();
            double intensity = pixel.GetAmount() / maxAmount;
            if (intensity < 0.0) intensity = 0.0;
            if (intensity > 1.0) intensity = 1.0;
            framePixels[idx++] = color.r;
            framePixels[idx++] = color.g;
            framePixels[idx++] = color.b;
            framePixels[idx++] = static_cast<std::uint8_t>(intensity * 255.0);
        }
    }

    texture.update(framePixels.data());
    window.draw(sprite);
}

void Main::Event(sf::RenderWindow&window, bool& isDragging) {
    while (auto event = window.pollEvent()) {

        if (event->is<sf::Event::Closed>()) {
            window.close();
        }

        if (event->is<sf::Event::MouseButtonPressed>()) {
            auto e = event->getIf<sf::Event::MouseButtonPressed>();
            if (e && e->button == sf::Mouse::Button::Left) {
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

void Main::Loop(sf::RenderWindow& window, unsigned int width, unsigned int height) {
    bool isDragging = false;

    sf::Clock clock;
    int frameCount = 0;
    float timer = 0.0f;

    while (window.isOpen()) {
        Event(window, isDragging);

        float deltaTime = clock.restart().asSeconds();
        timer += deltaTime;
        frameCount++;

        window.clear(sf::Color::Black);

        if (timer >= 1.0f) {
            int fps = frameCount;
            window.setTitle("Liquid Simulator - FPS: " + std::to_string(fps));

            frameCount = 0;
            timer = 0.0f;
        }

        if (isDragging) {
            sf::Vector2i pos = sf::Mouse::getPosition(window);

            if (!panel.IsInside(pos.x)) {
                int x = pos.x;
                int y = pos.y;

                if (x >= 0 && x < static_cast<int>(width) && y >= 0 && y < static_cast<int>(height)) {
                    map.GetPixels()[y][x].SetAmount(brush.GetAmount());
                    map.GetPixels()[y][x].SetColor(brush.GetColor());
                }
            }
        }
        map.Update();
        NextFrame(window);
        panel.Draw(window);
        window.display();
    }
}