#pragma once

#include "GUIObject.hpp"
#include <string>

class Label : public GUIObject {
public:
    explicit Label(std::string text = {});
    void SetPosition(sf::Vector2f position) override;
    void SetSize(sf::Vector2f size) override;
    void SetText(std::string text);
    void SetColor(sf::Color color);
    void Draw(sf::RenderTarget& target, const sf::Font& font) const override;
    bool HandleEvent(const sf::Event& event, sf::Vector2f mousePosition) override;

private:
    std::string text;
    sf::Color color = sf::Color::White;
};
