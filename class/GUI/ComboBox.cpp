#include "ComboBox.hpp"
#include "ControlDrawing.hpp"
#include <algorithm>
#include <utility>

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
bool ComboBox::IsExpanded() const { return expanded; }
void ComboBox::Draw(sf::RenderTarget& target, const sf::Font& font) const {
    gui::DrawControlBackground(target, position, size);
    const std::string selected = options.empty() ? "(none)" : options[selectedIndex];
    gui::DrawText(target, font, label + ": " + selected + (expanded ? "  ^" : "  v"),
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
            gui::DrawText(target, font, options[i],
                {rowPosition.x + 5.0f, rowPosition.y + 3.0f}, 12);
        }
    }
}
bool ComboBox::HandleEvent(const sf::Event& event, sf::Vector2f mousePosition) {
    if (!gui::IsMousePress(event))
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
