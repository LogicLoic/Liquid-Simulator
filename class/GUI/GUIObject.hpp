#pragma once

#include <SFML/Graphics.hpp>

class GUIObject {
public:
    virtual ~GUIObject() = default;

    virtual void SetPosition(sf::Vector2f position) = 0;
    virtual void SetSize(sf::Vector2f size) = 0;
    virtual void Draw(sf::RenderTarget& target, const sf::Font& font) const = 0;
    virtual bool HandleEvent(const sf::Event& event, sf::Vector2f mousePosition) = 0;

protected:
    sf::Vector2f position;
    sf::Vector2f size;

    bool Contains(sf::Vector2f point) const {
        return point.x >= position.x && point.x <= position.x + size.x &&
            point.y >= position.y && point.y <= position.y + size.y;
    }
};
