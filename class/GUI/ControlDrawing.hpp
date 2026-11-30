#pragma once

#include "GUIObject.hpp"
#include <string>

namespace gui {
inline bool IsMousePress(const sf::Event& event) {
    return event.is<sf::Event::MouseButtonPressed>();
}

inline void DrawText(sf::RenderTarget& target, const sf::Font& font,
    const std::string& value, sf::Vector2f at, unsigned int characterSize = 12,
    sf::Color color = sf::Color::White) {
    sf::Text text(font, value, characterSize);
    text.setFillColor(color);
    text.setPosition(at);
    target.draw(text);
}

inline void DrawControlBackground(sf::RenderTarget& target, sf::Vector2f position,
    sf::Vector2f size, sf::Color color = sf::Color(68, 68, 68)) {
    sf::RectangleShape background(size);
    background.setPosition(position);
    background.setFillColor(color);
    background.setOutlineColor(sf::Color(115, 115, 115));
    background.setOutlineThickness(1.0f);
    target.draw(background);
}
}
