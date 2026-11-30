#pragma once

#include "GUIObject.hpp"
#include <string>
#include <vector>

class Label : public GUIObject {
public:
    explicit Label(std::string text = {});
    void SetPosition(sf::Vector2f position) override;
    void SetSize(sf::Vector2f size) override;
    void SetText(std::string text);
    void SetColor(sf::Color color);
    void Draw(sf::RenderTarget& target, const sf::Font& font) const override;
    bool HandleEvent(const sf::Event& event, sf::Vector2f mousePosition) override;

private:
    std::string text;
    sf::Color color = sf::Color::White;
};

class Button : public GUIObject {
public:
    explicit Button(std::string text = {});
    void SetPosition(sf::Vector2f position) override;
    void SetSize(sf::Vector2f size) override;
    void SetText(std::string text);
    void Draw(sf::RenderTarget& target, const sf::Font& font) const override;
    bool HandleEvent(const sf::Event& event, sf::Vector2f mousePosition) override;

private:
    std::string text;
};

class TextBox : public GUIObject {
public:
    TextBox(std::string label, std::string value);
    void SetPosition(sf::Vector2f position) override;
    void SetSize(sf::Vector2f size) override;
    void SetValue(std::string value);
    const std::string& GetValue() const;
    void LoseFocus();
    void Draw(sf::RenderTarget& target, const sf::Font& font) const override;
    bool HandleEvent(const sf::Event& event, sf::Vector2f mousePosition) override;

private:
    std::string label;
    std::string value;
    bool focused = false;
    bool replaceOnNextEdit = false;
};

class ComboBox : public GUIObject {
public:
    ComboBox(std::string label, std::vector<std::string> options);
    void SetPosition(sf::Vector2f position) override;
    void SetSize(sf::Vector2f size) override;
    void SetOptions(std::vector<std::string> options);
    std::size_t GetSelectedIndex() const;
    void SetSelectedIndex(std::size_t index);
    void Draw(sf::RenderTarget& target, const sf::Font& font) const override;
    bool HandleEvent(const sf::Event& event, sf::Vector2f mousePosition) override;

private:
    std::string label;
    std::vector<std::string> options;
    std::size_t selectedIndex = 0;
    bool expanded = false;
};

class RadioButtonGroup : public GUIObject {
public:
    RadioButtonGroup(std::vector<std::string> options, std::size_t selectedIndex = 0);
    void SetPosition(sf::Vector2f position) override;
    void SetSize(sf::Vector2f size) override;
    std::size_t GetSelectedIndex() const;
    void Draw(sf::RenderTarget& target, const sf::Font& font) const override;
    bool HandleEvent(const sf::Event& event, sf::Vector2f mousePosition) override;

private:
    std::vector<std::string> options;
    std::size_t selectedIndex;
};

class CheckBox : public GUIObject {
public:
    CheckBox(std::string label, bool checked = false);
    void SetPosition(sf::Vector2f position) override;
    void SetSize(sf::Vector2f size) override;
    bool IsChecked() const;
    void Draw(sf::RenderTarget& target, const sf::Font& font) const override;
    bool HandleEvent(const sf::Event& event, sf::Vector2f mousePosition) override;

private:
    std::string label;
    bool checked;
};

class SpinBox : public GUIObject {
public:
    SpinBox(std::string label, int value, int minimum, int maximum);
    void SetPosition(sf::Vector2f position) override;
    void SetSize(sf::Vector2f size) override;
    int GetValue() const;
    void Draw(sf::RenderTarget& target, const sf::Font& font) const override;
    bool HandleEvent(const sf::Event& event, sf::Vector2f mousePosition) override;

private:
    std::string label;
    int value;
    int minimum;
    int maximum;
};
