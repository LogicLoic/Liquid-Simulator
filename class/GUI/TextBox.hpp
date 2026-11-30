#pragma once

#include "GUIObject.hpp"
#include <string>

class TextBox : public GUIObject {
public:
    TextBox(std::string label, std::string value);
    void SetPosition(sf::Vector2f position) override;
    void SetSize(sf::Vector2f size) override;
    void SetValue(std::string value);
    const std::string& GetValue() const;
    void LoseFocus();
    void Draw(sf::RenderTarget& target, const sf::Font& font) const override;
    bool HandleEvent(const sf::Event& event, sf::Vector2f mousePosition) override;

private:
    std::string label;
    std::string value;
    bool focused = false;
};
