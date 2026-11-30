#include "CheckBox.hpp"
#include "ControlDrawing.hpp"
#include <utility>

CheckBox::CheckBox(std::string label, bool checked)
    : label(std::move(label)), checked(checked) {}
void CheckBox::SetPosition(sf::Vector2f value) { position = value; }
void CheckBox::SetSize(sf::Vector2f value) { size = value; }
bool CheckBox::IsChecked() const { return checked; }
void CheckBox::Draw(sf::RenderTarget& target, const sf::Font& font) const {
    gui::DrawControlBackground(target, position, size, sf::Color(50, 50, 50));
    sf::RectangleShape box({13.0f, 13.0f});
    box.setPosition({position.x + 3.0f, position.y + 3.0f});
    box.setFillColor(checked ? sf::Color(90, 180, 195) : sf::Color(32, 32, 32));
    box.setOutlineColor(sf::Color(190, 190, 190));
    box.setOutlineThickness(1.0f);
    target.draw(box);
    gui::DrawText(target, font, label, {position.x + 22.0f, position.y + 2.0f}, 12);
}
bool CheckBox::HandleEvent(const sf::Event& event, sf::Vector2f mousePosition) {
    if (!gui::IsMousePress(event) || !Contains(mousePosition))
        return false;
    checked = !checked;
    return true;
}
