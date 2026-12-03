#pragma once

#include "GUIObject.hpp"
#include <string>

class Slider : public GUIObject {
public:
    Slider(std::string label, int value, int minimum, int maximum,
        std::string valueSuffix = "x");
    void SetPosition(sf::Vector2f position) override;
    void SetSize(sf::Vector2f size) override;
    int GetValue() const;
    void Draw(sf::RenderTarget& target, const sf::Font& font) const override;
    bool HandleEvent(const sf::Event& event, sf::Vector2f mousePosition) override;

private:
    void SetValueFromPosition(float x);

    std::string label;
    std::string valueSuffix;
    int value;
    int minimum;
    int maximum;
    bool dragging = false;
};
