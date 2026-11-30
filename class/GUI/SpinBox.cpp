#include "SpinBox.hpp"
#include "ControlDrawing.hpp"
#include <algorithm>
#include <string>
#include <utility>

SpinBox::SpinBox(std::string label, int value, int minimum, int maximum)
    : label(std::move(label)), value(value), minimum(minimum), maximum(maximum) {}
void SpinBox::SetPosition(sf::Vector2f value) { position = value; }
void SpinBox::SetSize(sf::Vector2f value) { size = value; }
int SpinBox::GetValue() const { return value; }
void SpinBox::Draw(sf::RenderTarget& target, const sf::Font& font) const {
    gui::DrawControlBackground(target, position, size, sf::Color(50, 50, 50));
    gui::DrawText(target, font, label, {position.x + 4.0f, position.y + 3.0f}, 12);
    const float buttonWidth = 22.0f;
    gui::DrawControlBackground(target,
        {position.x + size.x - buttonWidth * 2.0f, position.y},
        {buttonWidth, size.y}, sf::Color(82, 82, 82));
    gui::DrawControlBackground(target,
        {position.x + size.x - buttonWidth, position.y},
        {buttonWidth, size.y}, sf::Color(82, 82, 82));
    gui::DrawText(target, font, "-", {position.x + size.x - 39.0f, position.y + 2.0f}, 14);
    gui::DrawText(target, font, std::to_string(value),
        {position.x + size.x - 63.0f, position.y + 3.0f}, 12);
    gui::DrawText(target, font, "+", {position.x + size.x - 15.0f, position.y + 2.0f}, 14);
}
bool SpinBox::HandleEvent(const sf::Event& event, sf::Vector2f mousePosition) {
    if (!gui::IsMousePress(event) || !Contains(mousePosition))
        return false;
    if (mousePosition.x >= position.x + size.x - 22.0f)
        value = std::min(value + 1, maximum);
    else if (mousePosition.x >= position.x + size.x - 44.0f)
        value = std::max(value - 1, minimum);
    return true;
}
