#pragma once

#include "GUIObject.hpp"
#include <string>

class Button : public GUIObject {
public:
    explicit Button(std::string text = {});
    void SetPosition(sf::Vector2f position) override;
    void SetSize(sf::Vector2f size) override;
    void SetText(std::string text);
    void Draw(sf::RenderTarget& target, const sf::Font& font) const override;
    bool HandleEvent(const sf::Event& event, sf::Vector2f mousePosition) override;

private:
    std::string text;
};
