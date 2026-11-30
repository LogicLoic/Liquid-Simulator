#pragma once

#include "GUIObject.hpp"
#include <string>

class SpinBox : public GUIObject {
public:
    SpinBox(std::string label, int value, int minimum, int maximum);
    void SetPosition(sf::Vector2f position) override;
    void SetSize(sf::Vector2f size) override;
    int GetValue() const;
    void Draw(sf::RenderTarget& target, const sf::Font& font) const override;
    bool HandleEvent(const sf::Event& event, sf::Vector2f mousePosition) override;

private:
    std::string label;
    int value;
    int minimum;
    int maximum;
};
