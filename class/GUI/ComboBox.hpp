#pragma once

#include "GUIObject.hpp"
#include <string>
#include <vector>

class ComboBox : public GUIObject {
public:
    ComboBox(std::string label, std::vector<std::string> options);
    void SetPosition(sf::Vector2f position) override;
    void SetSize(sf::Vector2f size) override;
    void SetOptions(std::vector<std::string> options);
    std::size_t GetSelectedIndex() const;
    void SetSelectedIndex(std::size_t index);
    bool IsExpanded() const;
    void Draw(sf::RenderTarget& target, const sf::Font& font) const override;
    bool HandleEvent(const sf::Event& event, sf::Vector2f mousePosition) override;

private:
    std::string label;
    std::vector<std::string> options;
    std::size_t selectedIndex = 0;
    bool expanded = false;
};
