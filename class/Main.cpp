#include "Main.hpp"
#include <iostream>

Main::Main(unsigned int width, unsigned int height)
    : map(width, height),
      vertices(sf::PrimitiveType::Points, static_cast<std::size_t>(width) * height)
    {
        int panelWidth = width /4;
        sf::RenderWindow window(
            sf::VideoMode({width + panelWidth, height}),
            "Liquid Simulator",
            sf::State::Windowed
        );
        panel.UpdateLayout(window);

        std::size_t idx = 0;
        for (unsigned int y = 0; y < height; ++y) {
            for (unsigned int x = 0; x < width; ++x) {
                vertices[idx].position = sf::Vector2f(
                    static_cast<float>(x),
                    static_cast<float>(y)
                );
                ++idx;
            }
        }

        Loop(window, width, height);
}

Main::~Main() {}

void Main::NextFrame(sf::RenderWindow& window) {
    const auto& pixels = map.GetPixels();
    std::size_t idx = 0;

    for (const auto& row : pixels) {
        for (const auto& pixel : row) {
            sf::Color color = pixel.GetColor();
            double intensity = pixel.GetAmount() / maxAmount;
            if (intensity < 0.0) intensity = 0.0;
            if (intensity > 1.0) intensity = 1.0;
            color.a = static_cast<decltype(color.a)>(intensity * 255.0);
            vertices[idx].color = color;
            idx++;
        }
    }

    window.draw(vertices);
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

                if (y >= 0 && y < height) {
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