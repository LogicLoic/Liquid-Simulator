#include "Label.hpp"
#include "ControlDrawing.hpp"
#include <utility>

Label::Label(std::string text) : text(std::move(text)) {}
void Label::SetPosition(sf::Vector2f value) { position = value; }
void Label::SetSize(sf::Vector2f value) { size = value; }
void Label::SetText(std::string value) { text = std::move(value); }
void Label::SetColor(sf::Color value) { color = value; }
void Label::Draw(sf::RenderTarget& target, const sf::Font& font) const {
    gui::DrawText(target, font, text, position, 12, color);
}
bool Label::HandleEvent(const sf::Event&, sf::Vector2f) { return false; }
