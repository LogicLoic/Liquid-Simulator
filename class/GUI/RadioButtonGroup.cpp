#include "RadioButtonGroup.hpp"
#include "ControlDrawing.hpp"
#include <algorithm>
#include <utility>

RadioButtonGroup::RadioButtonGroup(std::vector<std::string> options,
    std::size_t selectedIndex)
    : options(std::move(options)), selectedIndex(selectedIndex) {
    if (this->options.empty())
        this->selectedIndex = 0;
    else if (this->selectedIndex >= this->options.size())
        this->selectedIndex = 0;
}
void RadioButtonGroup::SetPosition(sf::Vector2f value) { position = value; }
void RadioButtonGroup::SetSize(sf::Vector2f value) { size = value; }
std::size_t RadioButtonGroup::GetSelectedIndex() const { return selectedIndex; }
void RadioButtonGroup::Draw(sf::RenderTarget& target, const sf::Font& font) const {
    if (options.empty())
        return;
    const float rowHeight = size.y / static_cast<float>(options.size());
    for (std::size_t i = 0; i < options.size(); ++i) {
        const sf::Vector2f center(position.x + 9.0f,
            position.y + rowHeight * (static_cast<float>(i) + 0.5f));
        sf::CircleShape outer(6.0f);
        outer.setOrigin({6.0f, 6.0f});
        outer.setPosition(center);
        outer.setFillColor(sf::Color::Transparent);
        outer.setOutlineColor(sf::Color(205, 205, 205));
        outer.setOutlineThickness(1.0f);
        target.draw(outer);
        if (i == selectedIndex) {
            sf::CircleShape inner(3.0f);
            inner.setOrigin({3.0f, 3.0f});
            inner.setPosition(center);
            inner.setFillColor(sf::Color(120, 210, 230));
            target.draw(inner);
        }
        gui::DrawText(target, font, options[i],
            {position.x + 21.0f, center.y - 8.0f}, 12);
    }
}
bool RadioButtonGroup::HandleEvent(const sf::Event& event, sf::Vector2f mousePosition) {
    if (!gui::IsMousePress(event) || !Contains(mousePosition) || options.empty())
        return false;
    const float rowHeight = size.y / static_cast<float>(options.size());
    selectedIndex = std::min(static_cast<std::size_t>(
        (mousePosition.y - position.y) / rowHeight), options.size() - 1);
    return true;
}
