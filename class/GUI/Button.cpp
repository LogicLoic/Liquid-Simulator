#include "Button.hpp"
#include "ControlDrawing.hpp"
#include <utility>

Button::Button(std::string text) : text(std::move(text)) {}
void Button::SetPosition(sf::Vector2f value) { position = value; }
void Button::SetSize(sf::Vector2f value) { size = value; }
void Button::SetText(std::string value) { text = std::move(value); }
void Button::Draw(sf::RenderTarget& target, const sf::Font& font) const {
    gui::DrawControlBackground(target, position, size, sf::Color(82, 82, 82));
    gui::DrawText(target, font, text, {position.x + 5.0f, position.y + 3.0f}, 12);
}
bool Button::HandleEvent(const sf::Event& event, sf::Vector2f mousePosition) {
    return gui::IsMousePress(event) && Contains(mousePosition);
}
