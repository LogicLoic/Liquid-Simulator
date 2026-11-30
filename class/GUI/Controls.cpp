#include "Controls.hpp"
#include <algorithm>
#include <utility>

namespace {
bool IsMousePress(const sf::Event& event) {
    return event.is<sf::Event::MouseButtonPressed>();
}

void DrawText(sf::RenderTarget& target, const sf::Font& font, const std::string& value,
    sf::Vector2f at, unsigned int characterSize = 12, sf::Color color = sf::Color::White) {
    sf::Text text(font, value, characterSize);
    text.setFillColor(color);
    text.setPosition(at);
    target.draw(text);
}

void DrawControlBackground(sf::RenderTarget& target, sf::Vector2f position,
    sf::Vector2f size, sf::Color color = sf::Color(68, 68, 68)) {
    sf::RectangleShape background(size);
    background.setPosition(position);
    background.setFillColor(color);
    background.setOutlineColor(sf::Color(115, 115, 115));
    background.setOutlineThickness(1.0f);
    target.draw(background);
}
}

Label::Label(std::string text) : text(std::move(text)) {}
void Label::SetPosition(sf::Vector2f value) { position = value; }
void Label::SetSize(sf::Vector2f value) { size = value; }
void Label::SetText(std::string value) { text = std::move(value); }
void Label::SetColor(sf::Color value) { color = value; }
void Label::Draw(sf::RenderTarget& target, const sf::Font& font) const {
    DrawText(target, font, text, position, 12, color);
}
bool Label::HandleEvent(const sf::Event&, sf::Vector2f) { return false; }

Button::Button(std::string text) : text(std::move(text)) {}
void Button::SetPosition(sf::Vector2f value) { position = value; }
void Button::SetSize(sf::Vector2f value) { size = value; }
void Button::SetText(std::string value) { text = std::move(value); }
void Button::Draw(sf::RenderTarget& target, const sf::Font& font) const {
    DrawControlBackground(target, position, size, sf::Color(82, 82, 82));
    DrawText(target, font, text, {position.x + 5.0f, position.y + 3.0f}, 12);
}
bool Button::HandleEvent(const sf::Event& event, sf::Vector2f mousePosition) {
    return IsMousePress(event) && Contains(mousePosition);
}

TextBox::TextBox(std::string label, std::string value)
    : label(std::move(label)), value(std::move(value)) {}
void TextBox::SetPosition(sf::Vector2f newPosition) { position = newPosition; }
void TextBox::SetSize(sf::Vector2f newSize) { size = newSize; }
void TextBox::SetValue(std::string newValue) { value = std::move(newValue); }
const std::string& TextBox::GetValue() const { return value; }
void TextBox::LoseFocus() {
    focused = false;
    replaceOnNextEdit = false;
}
void TextBox::Draw(sf::RenderTarget& target, const sf::Font& font) const {
    DrawControlBackground(target, position, size, focused ? sf::Color(55, 75, 88) : sf::Color(38, 38, 38));
    DrawText(target, font, label + ": " + (value.empty() ? "_" : value),
        {position.x + 5.0f, position.y + 3.0f}, 12);
}
bool TextBox::HandleEvent(const sf::Event& event, sf::Vector2f mousePosition) {
    if (IsMousePress(event)) {
        focused = Contains(mousePosition);
        replaceOnNextEdit = focused;
        return focused;
    }

    if (!focused)
        return false;

    if (const auto* key = event.getIf<sf::Event::KeyPressed>()) {
        if (key->code == sf::Keyboard::Key::Backspace) {
            if (replaceOnNextEdit)
                value.clear();
            else if (!value.empty())
                value.pop_back();
            replaceOnNextEdit = false;
        }
        return true;
    }

    if (const auto* entered = event.getIf<sf::Event::TextEntered>()) {
        if (entered->unicode >= 32 && entered->unicode <= 126) {
            if (replaceOnNextEdit)
                value.clear();
            value.push_back(static_cast<char>(entered->unicode));
            replaceOnNextEdit = false;
        }
        return true;
    }

    return false;
}

ComboBox::ComboBox(std::string label, std::vector<std::string> options)
    : label(std::move(label)), options(std::move(options)) {}
void ComboBox::SetPosition(sf::Vector2f value) { position = value; }
void ComboBox::SetSize(sf::Vector2f value) { size = value; }
void ComboBox::SetOptions(std::vector<std::string> value) {
    options = std::move(value);
    expanded = false;
    if (options.empty())
        selectedIndex = 0;
    else if (selectedIndex >= options.size())
        selectedIndex = options.size() - 1;
}
std::size_t ComboBox::GetSelectedIndex() const { return selectedIndex; }
void ComboBox::SetSelectedIndex(std::size_t index) {
    if (index < options.size())
        selectedIndex = index;
}
void ComboBox::Draw(sf::RenderTarget& target, const sf::Font& font) const {
    DrawControlBackground(target, position, size);
    const std::string selected = options.empty() ? "(none)" : options[selectedIndex];
    DrawText(target, font, label + ": " + selected + (expanded ? "  ^" : "  v"),
        {position.x + 5.0f, position.y + 3.0f}, 12);
    if (expanded) {
        const float rowHeight = 20.0f;
        const float popupY = position.y + size.y;
        sf::RectangleShape popup({size.x, rowHeight * static_cast<float>(options.size())});
        popup.setPosition({position.x, popupY});
        popup.setFillColor(sf::Color(38, 38, 38));
        popup.setOutlineColor(sf::Color(150, 150, 150));
        popup.setOutlineThickness(1.0f);
        target.draw(popup);
        for (std::size_t i = 0; i < options.size(); ++i) {
            const sf::Vector2f rowPosition(position.x, popupY + rowHeight * static_cast<float>(i));
            if (i == selectedIndex) {
                sf::RectangleShape highlight({size.x, rowHeight});
                highlight.setPosition(rowPosition);
                highlight.setFillColor(sf::Color(65, 95, 110));
                target.draw(highlight);
            }
            DrawText(target, font, options[i], {rowPosition.x + 5.0f, rowPosition.y + 3.0f}, 12);
        }
    }
}
bool ComboBox::HandleEvent(const sf::Event& event, sf::Vector2f mousePosition) {
    if (!IsMousePress(event))
        return false;

    if (expanded) {
        const sf::FloatRect popupBounds({position.x, position.y + size.y},
            {size.x, 20.0f * static_cast<float>(options.size())});
        if (popupBounds.contains(mousePosition)) {
            const float rowHeight = 20.0f;
            selectedIndex = std::min(static_cast<std::size_t>(
                (mousePosition.y - position.y - size.y) / rowHeight), options.size() - 1);
            expanded = false;
            return true;
        }
        expanded = false;
    }

    if (!Contains(mousePosition))
        return false;
    expanded = !options.empty();
    return true;
}

RadioButtonGroup::RadioButtonGroup(std::vector<std::string> options, std::size_t selectedIndex)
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
        const sf::Vector2f center(position.x + 9.0f, position.y + rowHeight * (static_cast<float>(i) + 0.5f));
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
        DrawText(target, font, options[i], {position.x + 21.0f, center.y - 8.0f}, 12);
    }
}
bool RadioButtonGroup::HandleEvent(const sf::Event& event, sf::Vector2f mousePosition) {
    if (!IsMousePress(event) || !Contains(mousePosition) || options.empty())
        return false;
    const float rowHeight = size.y / static_cast<float>(options.size());
    selectedIndex = std::min(static_cast<std::size_t>((mousePosition.y - position.y) / rowHeight),
        options.size() - 1);
    return true;
}

CheckBox::CheckBox(std::string label, bool checked)
    : label(std::move(label)), checked(checked) {}
void CheckBox::SetPosition(sf::Vector2f value) { position = value; }
void CheckBox::SetSize(sf::Vector2f value) { size = value; }
bool CheckBox::IsChecked() const { return checked; }
void CheckBox::Draw(sf::RenderTarget& target, const sf::Font& font) const {
    DrawControlBackground(target, position, size, sf::Color(50, 50, 50));
    sf::RectangleShape box({13.0f, 13.0f});
    box.setPosition({position.x + 3.0f, position.y + 3.0f});
    box.setFillColor(checked ? sf::Color(90, 180, 195) : sf::Color(32, 32, 32));
    box.setOutlineColor(sf::Color(190, 190, 190));
    box.setOutlineThickness(1.0f);
    target.draw(box);
    DrawText(target, font, label, {position.x + 22.0f, position.y + 2.0f}, 12);
}
bool CheckBox::HandleEvent(const sf::Event& event, sf::Vector2f mousePosition) {
    if (!IsMousePress(event) || !Contains(mousePosition))
        return false;
    checked = !checked;
    return true;
}

SpinBox::SpinBox(std::string label, int value, int minimum, int maximum)
    : label(std::move(label)), value(value), minimum(minimum), maximum(maximum) {}
void SpinBox::SetPosition(sf::Vector2f value) { position = value; }
void SpinBox::SetSize(sf::Vector2f value) { size = value; }
int SpinBox::GetValue() const { return value; }
void SpinBox::Draw(sf::RenderTarget& target, const sf::Font& font) const {
    DrawControlBackground(target, position, size, sf::Color(50, 50, 50));
    DrawText(target, font, label, {position.x + 4.0f, position.y + 3.0f}, 12);
    const float buttonWidth = 22.0f;
    DrawControlBackground(target, {position.x + size.x - buttonWidth * 2.0f, position.y},
        {buttonWidth, size.y}, sf::Color(82, 82, 82));
    DrawControlBackground(target, {position.x + size.x - buttonWidth, position.y},
        {buttonWidth, size.y}, sf::Color(82, 82, 82));
    DrawText(target, font, "-", {position.x + size.x - 39.0f, position.y + 2.0f}, 14);
    DrawText(target, font, std::to_string(value), {position.x + size.x - 63.0f, position.y + 3.0f}, 12);
    DrawText(target, font, "+", {position.x + size.x - 15.0f, position.y + 2.0f}, 14);
}
bool SpinBox::HandleEvent(const sf::Event& event, sf::Vector2f mousePosition) {
    if (!IsMousePress(event) || !Contains(mousePosition))
        return false;
    if (mousePosition.x >= position.x + size.x - 22.0f)
        value = std::min(value + 1, maximum);
    else if (mousePosition.x >= position.x + size.x - 44.0f)
        value = std::max(value - 1, minimum);
    return true;
}
