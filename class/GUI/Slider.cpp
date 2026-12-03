#include "Slider.hpp"
#include "ControlDrawing.hpp"
#include <algorithm>
#include <cmath>
#include <string>
#include <utility>

namespace {
constexpr float HorizontalPadding = 10.0f;
constexpr float ThumbRadius = 6.0f;
}

Slider::Slider(std::string label, int value, int minimum, int maximum,
    std::string valueSuffix)
    : label(std::move(label)), valueSuffix(std::move(valueSuffix)),
      value(value), minimum(minimum),
      maximum(std::max(minimum, maximum)) {
    this->value = std::clamp(this->value, this->minimum, this->maximum);
}

void Slider::SetPosition(sf::Vector2f value) { position = value; }
void Slider::SetSize(sf::Vector2f value) { size = value; }
int Slider::GetValue() const { return value; }

void Slider::Draw(sf::RenderTarget& target, const sf::Font& font) const {
    gui::DrawControlBackground(target, position, size, sf::Color(50, 50, 50));
    gui::DrawText(target, font, label, {position.x + 4.0f, position.y + 2.0f}, 11);
    gui::DrawText(target, font, std::to_string(value) + valueSuffix,
        {position.x + size.x - 42.0f, position.y + 2.0f}, 11);

    const float trackLeft = position.x + HorizontalPadding + ThumbRadius;
    const float trackRight = std::max(trackLeft,
        position.x + size.x - HorizontalPadding - ThumbRadius);
    const float trackY = position.y + size.y - 8.0f;
    sf::RectangleShape track({trackRight - trackLeft, 3.0f});
    track.setPosition({trackLeft, trackY});
    track.setFillColor(sf::Color(125, 125, 125));
    target.draw(track);

    const float ratio = maximum == minimum ? 0.0f :
        static_cast<float>(value - minimum) / static_cast<float>(maximum - minimum);
    sf::CircleShape thumb(ThumbRadius);
    thumb.setOrigin({ThumbRadius, ThumbRadius});
    thumb.setPosition({trackLeft + ratio * (trackRight - trackLeft), trackY + 1.5f});
    thumb.setFillColor(sf::Color(145, 205, 230));
    thumb.setOutlineColor(sf::Color(225, 235, 240));
    thumb.setOutlineThickness(1.0f);
    target.draw(thumb);
}

bool Slider::HandleEvent(const sf::Event& event, sf::Vector2f mousePosition) {
    if (const auto* pressed = event.getIf<sf::Event::MouseButtonPressed>()) {
        if (pressed->button != sf::Mouse::Button::Left || !Contains(mousePosition))
            return false;
        dragging = true;
        SetValueFromPosition(mousePosition.x);
        return true;
    }

    if (const auto* released = event.getIf<sf::Event::MouseButtonReleased>()) {
        if (released->button != sf::Mouse::Button::Left || !dragging)
            return false;
        dragging = false;
        return true;
    }

    if (event.is<sf::Event::MouseMoved>() && dragging) {
        SetValueFromPosition(mousePosition.x);
        return true;
    }
    return false;
}

void Slider::SetValueFromPosition(float x) {
    if (maximum == minimum)
        return;

    const float trackLeft = position.x + HorizontalPadding + ThumbRadius;
    const float trackRight = std::max(trackLeft,
        position.x + size.x - HorizontalPadding - ThumbRadius);
    const float ratio = trackRight == trackLeft ? 0.0f :
        std::clamp((x - trackLeft) / (trackRight - trackLeft), 0.0f, 1.0f);
    value = minimum + static_cast<int>(
        std::lround(ratio * static_cast<float>(maximum - minimum)));
}
