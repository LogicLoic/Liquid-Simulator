#pragma once

#include "GUIObject.hpp"
#include <string>

class CheckBox : public GUIObject {
public:
    explicit CheckBox(std::string label, bool checked = false);
    void SetPosition(sf::Vector2f position) override;
    void SetSize(sf::Vector2f size) override;
    bool IsChecked() const;
    void Draw(sf::RenderTarget& target, const sf::Font& font) const override;
    bool HandleEvent(const sf::Event& event, sf::Vector2f mousePosition) override;

private:
    std::string label;
    bool checked;
};
