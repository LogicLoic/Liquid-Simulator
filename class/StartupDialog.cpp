#include "StartupDialog.hpp"
#include "GUI/Button.hpp"
#include "GUI/Label.hpp"
#include "GUI/RadioButtonGroup.hpp"
#include "GUI/SystemFont.hpp"
#include "GUI/TextBox.hpp"
#include <SFML/Graphics.hpp>
#include <charconv>
#include <cstdint>
#include <string>
#include <system_error>

namespace {
constexpr unsigned int MaximumDimension = 8192;
constexpr std::uint64_t MaximumGridCells = 2097152;

bool ParseDimension(const std::string& value, unsigned int& dimension) {
    if (value.empty())
        return false;

    unsigned int parsed = 0;
    const char* const end = value.data() + value.size();
    const auto result = std::from_chars(value.data(), end, parsed);
    if (result.ec != std::errc{} || result.ptr != end ||
        parsed == 0 || parsed > MaximumDimension)
        return false;

    dimension = parsed;
    return true;
}
}

bool ChooseGridSize(unsigned int& width, unsigned int& height, bool& fullscreen) {
    sf::Font font = gui::LoadSystemFont();
    const sf::VideoMode desktopMode = sf::VideoMode::getDesktopMode();
    const unsigned int fullscreenWidth =
        desktopMode.size.x - desktopMode.size.x / 5;
    const unsigned int fullscreenHeight = desktopMode.size.y;

    sf::RenderWindow prompt(sf::VideoMode({500, 320}), "Simulation settings",
        sf::Style::Titlebar | sf::Style::Close, sf::State::Windowed);
    prompt.setFramerateLimit(30);

    Label heading("Choose grid dimensions and window mode");
    heading.SetPosition({20.0f, 20.0f});
    heading.SetSize({460.0f, 20.0f});

    RadioButtonGroup windowMode({"Windowed", "Full screen"});
    windowMode.SetPosition({20.0f, 52.0f});
    windowMode.SetSize({180.0f, 48.0f});

    TextBox widthInput("Width (cells)", "1100");
    widthInput.SetPosition({20.0f, 112.0f});
    widthInput.SetSize({210.0f, 28.0f});

    TextBox heightInput("Height (cells)", "800");
    heightInput.SetPosition({250.0f, 112.0f});
    heightInput.SetSize({210.0f, 28.0f});

    Label fullscreenSize("Grid width: " + std::to_string(fullscreenWidth) +
        " (screen width minus panel)");
    fullscreenSize.SetPosition({20.0f, 112.0f});
    fullscreenSize.SetSize({460.0f, 18.0f});

    Label fullscreenHeightInfo("Grid height: " + std::to_string(fullscreenHeight) +
        " (full screen height)");
    fullscreenHeightInfo.SetPosition({20.0f, 138.0f});
    fullscreenHeightInfo.SetSize({460.0f, 18.0f});

    Label limits("Windowed limit: 1-8192 per side; 2,097,152 cells maximum.");
    limits.SetPosition({20.0f, 174.0f});
    limits.SetSize({460.0f, 18.0f});

    Label status;
    status.SetPosition({20.0f, 202.0f});
    status.SetSize({460.0f, 18.0f});
    status.SetColor(sf::Color(255, 155, 125));

    Button cancelButton("Cancel");
    cancelButton.SetPosition({332.0f, 270.0f});
    cancelButton.SetSize({76.0f, 28.0f});

    Button createButton("Create");
    createButton.SetPosition({424.0f, 270.0f});
    createButton.SetSize({56.0f, 28.0f});

    bool accepted = false;
    const auto acceptDimensions = [&]() {
        unsigned int selectedWidth = 0;
        unsigned int selectedHeight = 0;
        const bool isFullscreen = windowMode.GetSelectedIndex() == 1;
        if (isFullscreen) {
            selectedWidth = fullscreenWidth;
            selectedHeight = fullscreenHeight;
        } else if (!ParseDimension(widthInput.GetValue(), selectedWidth) ||
            !ParseDimension(heightInput.GetValue(), selectedHeight)) {
            status.SetText("Enter valid dimensions within the limits above.");
            return;
        }

        if (selectedWidth == 0 || selectedHeight == 0 ||
            selectedWidth > MaximumDimension || selectedHeight > MaximumDimension) {
            status.SetText("The selected screen exceeds the supported dimensions.");
            return;
        }
        if (!isFullscreen &&
            static_cast<std::uint64_t>(selectedWidth) * selectedHeight >
                MaximumGridCells) {
            status.SetText("The grid exceeds the maximum supported cell count.");
            return;
        }

        width = selectedWidth;
        height = selectedHeight;
        fullscreen = isFullscreen;
        accepted = true;
        prompt.close();
    };

    while (prompt.isOpen()) {
        while (const auto event = prompt.pollEvent()) {
            if (event->is<sf::Event::Closed>()) {
                prompt.close();
                break;
            }

            const sf::Vector2i mousePixel = sf::Mouse::getPosition(prompt);
            const sf::Vector2f mousePosition(
                static_cast<float>(mousePixel.x), static_cast<float>(mousePixel.y));
            windowMode.HandleEvent(*event, mousePosition);
            if (windowMode.GetSelectedIndex() == 0) {
                widthInput.HandleEvent(*event, mousePosition);
                heightInput.HandleEvent(*event, mousePosition);
            } else {
                widthInput.LoseFocus();
                heightInput.LoseFocus();
            }

            if (const auto* key = event->getIf<sf::Event::KeyPressed>()) {
                if (key->code == sf::Keyboard::Key::Escape) {
                    prompt.close();
                    break;
                }
                if (key->code == sf::Keyboard::Key::Enter)
                    acceptDimensions();
            }

            if (createButton.HandleEvent(*event, mousePosition))
                acceptDimensions();
            if (cancelButton.HandleEvent(*event, mousePosition))
                prompt.close();
        }

        if (!prompt.isOpen())
            break;

        prompt.clear(sf::Color(32, 32, 32));
        heading.Draw(prompt, font);
        windowMode.Draw(prompt, font);
        if (windowMode.GetSelectedIndex() == 0) {
            widthInput.Draw(prompt, font);
            heightInput.Draw(prompt, font);
        } else {
            fullscreenSize.Draw(prompt, font);
            fullscreenHeightInfo.Draw(prompt, font);
        }
        limits.Draw(prompt, font);
        status.Draw(prompt, font);
        cancelButton.Draw(prompt, font);
        createButton.Draw(prompt, font);
        prompt.display();
    }

    return accepted;
}
