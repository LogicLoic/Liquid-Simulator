#pragma once

#include <SFML/Graphics.hpp>
#include <cstdlib>
#include <stdexcept>
#include <string>

namespace gui {
inline sf::Font LoadSystemFont() {
    sf::Font font;
    const char* windowsDirectory = std::getenv("WINDIR");
    const std::string windowsFont = windowsDirectory
        ? std::string(windowsDirectory) + "\\Fonts\\arial.ttf"
        : "C:\\Windows\\Fonts\\arial.ttf";
    if (!font.openFromFile(windowsFont) &&
        !font.openFromFile("C:\\Windows\\Fonts\\segoeui.ttf")) {
        throw std::runtime_error("Unable to load a system font.");
    }
    return font;
}
}
