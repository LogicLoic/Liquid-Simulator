#include "TextBox.hpp"
#include "ControlDrawing.hpp"
#include <utility>

TextBox::TextBox(std::string label, std::string value)
    : label(std::move(label)), value(std::move(value)) {}
void TextBox::SetPosition(sf::Vector2f newPosition) { position = newPosition; }
void TextBox::SetSize(sf::Vector2f newSize) { size = newSize; }
void TextBox::SetValue(std::string newValue) { value = std::move(newValue); }
const std::string& TextBox::GetValue() const { return value; }
void TextBox::LoseFocus() { focused = false; }
void TextBox::Draw(sf::RenderTarget& target, const sf::Font& font) const {
    gui::DrawControlBackground(target, position, size,
        focused ? sf::Color(55, 75, 88) : sf::Color(38, 38, 38));
    gui::DrawText(target, font, label + ": " + (value.empty() ? "_" : value),
        {position.x + 5.0f, position.y + 3.0f}, 12);
}
bool TextBox::HandleEvent(const sf::Event& event, sf::Vector2f mousePosition) {
    if (gui::IsMousePress(event)) {
        focused = Contains(mousePosition);
        return focused;
    }

    if (!focused)
        return false;

    if (const auto* key = event.getIf<sf::Event::KeyPressed>()) {
        if (key->code == sf::Keyboard::Key::Backspace && !value.empty())
            value.pop_back();
        return true;
    }

    if (const auto* entered = event.getIf<sf::Event::TextEntered>()) {
        if (entered->unicode >= 32 && entered->unicode <= 126)
            value.push_back(static_cast<char>(entered->unicode));
        return true;
    }

    return false;
}
