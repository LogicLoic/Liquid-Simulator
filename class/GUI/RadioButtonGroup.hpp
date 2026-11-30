#pragma once

#include "GUIObject.hpp"
#include <string>
#include <vector>

class RadioButtonGroup : public GUIObject {
public:
    explicit RadioButtonGroup(std::vector<std::string> options,
        std::size_t selectedIndex = 0);
    void SetPosition(sf::Vector2f position) override;
    void SetSize(sf::Vector2f size) override;
    std::size_t GetSelectedIndex() const;
    void Draw(sf::RenderTarget& target, const sf::Font& font) const override;
    bool HandleEvent(const sf::Event& event, sf::Vector2f mousePosition) override;

private:
    std::vector<std::string> options;
    std::size_t selectedIndex;
};
