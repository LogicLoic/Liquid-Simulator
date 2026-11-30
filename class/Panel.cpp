#include "Panel.hpp"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <iomanip>
#include <sstream>
#include <stdexcept>

namespace {
sf::Font LoadPanelFont() {
    sf::Font font;
    const char* windowsDirectory = std::getenv("WINDIR");
    const std::string windowsFont = windowsDirectory
        ? std::string(windowsDirectory) + "\\Fonts\\arial.ttf"
        : "C:\\Windows\\Fonts\\arial.ttf";
    if (!font.openFromFile(windowsFont) &&
        !font.openFromFile("C:\\Windows\\Fonts\\segoeui.ttf")) {
        throw std::runtime_error("Unable to load a system font for the simulator panel.");
    }
    return font;
}

std::vector<std::string> LiquidNames(const std::vector<LiquidDefinition>& liquids) {
    std::vector<std::string> names;
    names.reserve(liquids.size());
    for (const LiquidDefinition& liquid : liquids)
        names.push_back(liquid.name);
    return names;
}
}

Panel::Panel()
    : font(LoadPanelFont()),
      liquids{{"Liquid 1", sf::Color(0, 255, 255)}},
      title("LIQUID SIMULATOR"),
      inputStatusLabel(),
      liquidSelector("Liquid", LiquidNames(liquids)),
      addLiquidButton("Add type"),
      removeLiquidButton("Remove type"),
      rgbTextBox("RGB (R,G,B)", "255, 0, 0"),
      toolModes({"Create liquid", "Remove liquid", "Create wall", "Create emitter"}),
      amountTextBox("Amount", "100"),
      brushSize("Brush size", 5, 1, 50),
      brushShape("Brush shape", {"Circle", "Square"}),
      speed({"Slow", "Normal", "Fast"}, 1),
      playButton("Play"),
      stopButton("Stop"),
      stepButton("Step"),
      pixelAmountLabel("Pixel under cursor: 0"),
      liquidTotalsLabel("Liquid totals:"),
      clearAllButton("Clear all"),
      clearSelectedButton("Clear selected"),
      clearEmittersButton("Clear emitters"),
      maxAmountTextBox("Max threshold", "1000"),
      emitterAmountTextBox("Emitter amount", "100"),
      emitterIntervalTextBox("Emitter interval (s)", "1"),
      emitterAdditional("Additional", false) {
    inputStatusLabel.SetColor(sf::Color(255, 155, 125));
    LayoutControls();
}

void Panel::UpdateLayout(sf::RenderWindow& window) {
    const sf::Vector2u windowSize = window.getSize();
    width = static_cast<float>(windowSize.x) * 0.2f;
    height = static_cast<float>(windowSize.y);
    xOffset = static_cast<float>(windowSize.x) - width;
    background.setSize({width, height});
    background.setPosition({xOffset, 0.0f});
    background.setFillColor(sf::Color(50, 50, 50));
    LayoutControls();
    scrollOffset = std::min(scrollOffset, std::max(0.0f, contentHeight - height));
}

void Panel::Draw(sf::RenderWindow& window) {
    const sf::View previousView = window.getView();
    window.setView(previousView);
    window.draw(background);

    sf::View panelView(sf::FloatRect({xOffset, scrollOffset}, {width, height}));
    const sf::Vector2u windowSize = window.getSize();
    panelView.setViewport(sf::FloatRect(
        {xOffset / static_cast<float>(windowSize.x), 0.0f},
        {width / static_cast<float>(windowSize.x), 1.0f}));
    window.setView(panelView);
    for (const GUIObject* control : GetControls()) {
        if (control == &liquidSelector || control == &brushShape)
            continue;
        control->Draw(window, font);
    }
    liquidSelector.Draw(window, font);
    brushShape.Draw(window, font);
    window.setView(previousView);
}

bool Panel::HandleEvent(const sf::Event& event, sf::Vector2i mousePosition) {
    if (event.is<sf::Event::MouseWheelScrolled>() && IsInside(mousePosition.x)) {
        const auto* wheel = event.getIf<sf::Event::MouseWheelScrolled>();
        if (wheel) {
            scrollOffset = std::clamp(scrollOffset - wheel->delta * 28.0f,
                0.0f, std::max(0.0f, contentHeight - height));
            return true;
        }
    }

    const sf::Vector2f panelMouse(static_cast<float>(mousePosition.x),
        static_cast<float>(mousePosition.y) + scrollOffset);
    if (liquidSelector.HandleEvent(event, panelMouse) ||
        brushShape.HandleEvent(event, panelMouse)) {
        rgbTextBox.LoseFocus();
        amountTextBox.LoseFocus();
        maxAmountTextBox.LoseFocus();
        emitterAmountTextBox.LoseFocus();
        emitterIntervalTextBox.LoseFocus();
        UpdateValidationStatus();
        return true;
    }

    bool handled = false;
    for (GUIObject* control : GetControls()) {
        if (control == &liquidSelector || control == &brushShape)
            continue;
        handled = control->HandleEvent(event, panelMouse) || handled;
    }

    if (addLiquidButton.HandleEvent(event, panelMouse))
        AddLiquidFromInput();
    if (removeLiquidButton.HandleEvent(event, panelMouse))
        RemoveSelectedLiquid();
    if (playButton.HandleEvent(event, panelMouse))
        playing = true;
    if (stopButton.HandleEvent(event, panelMouse))
        playing = false;
    if (stepButton.HandleEvent(event, panelMouse) && !playing)
        frameAdvanceRequested = true;
    if (clearAllButton.HandleEvent(event, panelMouse))
        clearAllRequested = true;
    if (clearSelectedButton.HandleEvent(event, panelMouse))
        clearSelectedRequested = true;
    if (clearEmittersButton.HandleEvent(event, panelMouse))
        clearEmittersRequested = true;

    UpdateValidationStatus();
    return handled || IsInside(mousePosition.x);
}

bool Panel::IsInside(int x) const {
    return x >= xOffset;
}

Panel::ToolMode Panel::GetToolMode() const {
    return static_cast<ToolMode>(toolModes.GetSelectedIndex());
}

sf::Color Panel::GetSelectedLiquidColor() const {
    const std::size_t selected = liquidSelector.GetSelectedIndex();
    return selected < liquids.size() ? liquids[selected].color : sf::Color::Transparent;
}

const std::vector<LiquidDefinition>& Panel::GetLiquids() const {
    return liquids;
}

bool Panel::ParsePositiveNumber(const std::string& value, double& result) {
    std::istringstream input(value);
    double parsed = 0.0;
    input >> parsed;
    if (!input || !std::isfinite(parsed) || parsed <= 0.0)
        return false;
    input >> std::ws;
    if (!input.eof())
        return false;
    result = parsed;
    return true;
}

double Panel::GetBrushAmount() const {
    double value = 0.0;
    return ParsePositiveNumber(amountTextBox.GetValue(), value) ? value : 100.0;
}

int Panel::GetBrushSize() const {
    return brushSize.GetValue();
}

bool Panel::IsCircleBrush() const {
    return brushShape.GetSelectedIndex() == 0;
}

int Panel::GetSpeedMultiplier() const {
    switch (speed.GetSelectedIndex()) {
    case 0: return 0;
    case 2: return 4;
    default: return 1;
    }
}

bool Panel::IsPlaying() const {
    return playing;
}

double Panel::GetMaxRenderingAmount() const {
    double value = 0.0;
    return ParsePositiveNumber(maxAmountTextBox.GetValue(), value) ? value : 1000.0;
}

double Panel::GetEmitterAmount() const {
    double value = 0.0;
    return ParsePositiveNumber(emitterAmountTextBox.GetValue(), value) ? value : 100.0;
}

double Panel::GetEmitterInterval() const {
    double value = 0.0;
    return ParsePositiveNumber(emitterIntervalTextBox.GetValue(), value) ? value : 1.0;
}

bool Panel::IsEmitterAdditional() const {
    return emitterAdditional.IsChecked();
}

bool Panel::ConsumeClearAll() {
    const bool requested = clearAllRequested;
    clearAllRequested = false;
    return requested;
}

bool Panel::ConsumeClearSelected() {
    const bool requested = clearSelectedRequested;
    clearSelectedRequested = false;
    return requested;
}

bool Panel::ConsumeClearEmitters() {
    const bool requested = clearEmittersRequested;
    clearEmittersRequested = false;
    return requested;
}

bool Panel::ConsumeFrameAdvance() {
    const bool requested = frameAdvanceRequested;
    frameAdvanceRequested = false;
    return requested;
}

void Panel::SetPixelAmount(double amount, bool isWall, sf::Color color) {
    pixelAmountLabel.SetColor(color);
    if (isWall) {
        pixelAmountLabel.SetText("Pixel under cursor: wall");
        return;
    }
    std::ostringstream text;
    text << "Pixel under cursor: " << std::fixed << std::setprecision(1) << amount;
    pixelAmountLabel.SetText(text.str());
}

void Panel::SetLiquidTotals(const std::vector<LiquidDefinition>& definitions,
    const std::vector<double>& totals) {
    const std::size_t count = std::min(definitions.size(), totals.size());
    liquidAmountLabels.resize(count);
    liquidTotalsLabel.SetText("Liquid totals:");
    for (std::size_t i = 0; i < count; ++i) {
        std::ostringstream text;
        text << definitions[i].name << ": " << std::fixed << std::setprecision(1) << totals[i];
        liquidAmountLabels[i].SetText(text.str());
        liquidAmountLabels[i].SetColor(definitions[i].color);
    }
    LayoutControls();
}

void Panel::LayoutControls() {
    const float left = xOffset + 8.0f;
    const float controlWidth = std::max(30.0f, width - 16.0f);
    float y = 8.0f;
    const float gap = 3.0f;

    title.SetPosition({left, y});
    title.SetSize({controlWidth, 17.0f});
    y += 19.0f;

    inputStatusLabel.SetPosition({left, y});
    inputStatusLabel.SetSize({controlWidth, 14.0f});
    y += 16.0f;

    liquidSelector.SetPosition({left, y});
    liquidSelector.SetSize({controlWidth, 22.0f});
    y += 25.0f;

    const float halfWidth = (controlWidth - 4.0f) / 2.0f;
    addLiquidButton.SetPosition({left, y});
    addLiquidButton.SetSize({halfWidth, 22.0f});
    removeLiquidButton.SetPosition({left + halfWidth + 4.0f, y});
    removeLiquidButton.SetSize({halfWidth, 22.0f});
    y += 25.0f;

    rgbTextBox.SetPosition({left, y});
    rgbTextBox.SetSize({controlWidth, 22.0f});
    y += 22.0f + gap;

    toolModes.SetPosition({left, y});
    const float toolHeight = 17.0f * 4.0f;
    toolModes.SetSize({controlWidth, toolHeight});
    y += toolHeight + gap;

    amountTextBox.SetPosition({left, y});
    amountTextBox.SetSize({controlWidth, 22.0f});
    y += 22.0f + gap;

    brushSize.SetPosition({left, y});
    brushSize.SetSize({controlWidth, 22.0f});
    y += 22.0f + gap;

    brushShape.SetPosition({left, y});
    brushShape.SetSize({controlWidth, 22.0f});
    y += 22.0f + gap;

    speed.SetPosition({left, y});
    speed.SetSize({controlWidth, 17.0f * 3.0f});
    y += 17.0f * 3.0f + gap;

    playButton.SetPosition({left, y});
    const float thirdWidth = (controlWidth - 8.0f) / 3.0f;
    playButton.SetSize({thirdWidth, 22.0f});
    stopButton.SetPosition({left + thirdWidth + 4.0f, y});
    stopButton.SetSize({thirdWidth, 22.0f});
    stepButton.SetPosition({left + (thirdWidth + 4.0f) * 2.0f, y});
    stepButton.SetSize({thirdWidth, 22.0f});
    y += 25.0f;

    pixelAmountLabel.SetPosition({left, y});
    pixelAmountLabel.SetSize({controlWidth, 17.0f});
    y += 19.0f;

    liquidTotalsLabel.SetPosition({left, y});
    liquidTotalsLabel.SetSize({controlWidth, 17.0f});
    y += 17.0f;
    for (std::size_t i = 0; i < liquidAmountLabels.size(); ++i) {
        liquidAmountLabels[i].SetPosition({left, y + 14.0f * static_cast<float>(i)});
        liquidAmountLabels[i].SetSize({controlWidth, 14.0f});
    }
    y += 14.0f * static_cast<float>(liquids.size()) + gap;

    clearAllButton.SetPosition({left, y});
    clearAllButton.SetSize({halfWidth, 22.0f});
    clearSelectedButton.SetPosition({left + halfWidth + 4.0f, y});
    clearSelectedButton.SetSize({halfWidth, 22.0f});
    y += 22.0f + gap;

    clearEmittersButton.SetPosition({left, y});
    clearEmittersButton.SetSize({controlWidth, 22.0f});
    y += 22.0f + gap;

    maxAmountTextBox.SetPosition({left, y});
    maxAmountTextBox.SetSize({controlWidth, 22.0f});
    y += 22.0f + gap;

    emitterAmountTextBox.SetPosition({left, y});
    emitterAmountTextBox.SetSize({controlWidth, 22.0f});
    y += 22.0f + gap;

    emitterIntervalTextBox.SetPosition({left, y});
    emitterIntervalTextBox.SetSize({controlWidth, 22.0f});
    y += 22.0f + gap;

    emitterAdditional.SetPosition({left, y});
    emitterAdditional.SetSize({controlWidth, 20.0f});
    contentHeight = y + 20.0f + 8.0f;
    scrollOffset = std::min(scrollOffset, std::max(0.0f, contentHeight - height));
}

std::vector<GUIObject*> Panel::GetControls() {
    std::vector<GUIObject*> controls = {
        &title, &inputStatusLabel, &liquidSelector, &addLiquidButton, &removeLiquidButton, &rgbTextBox,
        &toolModes, &amountTextBox, &brushSize, &brushShape, &speed,
        &playButton, &stopButton, &stepButton, &pixelAmountLabel, &liquidTotalsLabel,
        &clearAllButton, &clearSelectedButton, &clearEmittersButton, &maxAmountTextBox,
        &emitterAmountTextBox, &emitterIntervalTextBox, &emitterAdditional
    };
    for (Label& label : liquidAmountLabels)
        controls.push_back(&label);
    return controls;
}

void Panel::AddLiquidFromInput() {
    sf::Color color;
    if (!ParseRgb(rgbTextBox.GetValue(), color))
        return;

    std::ostringstream option;
    option << "Liquid " << liquids.size() + 1 << " ("
        << static_cast<int>(color.r) << ',' << static_cast<int>(color.g) << ','
        << static_cast<int>(color.b) << ')';
    liquids.push_back({option.str(), color});
    liquidSelector.SetOptions(LiquidNames(liquids));
    liquidSelector.SetSelectedIndex(liquids.size() - 1);
    LayoutControls();
}

bool Panel::ParseRgb(const std::string& value, sf::Color& color) {
    std::istringstream input(value);
    int red = 0;
    int green = 0;
    int blue = 0;
    char firstSeparator = '\0';
    char secondSeparator = '\0';
    if (!(input >> red >> firstSeparator >> green >> secondSeparator >> blue) ||
        firstSeparator != ',' || secondSeparator != ',' ||
        red < 0 || red > 255 || green < 0 || green > 255 || blue < 0 || blue > 255)
        return false;
    input >> std::ws;
    if (!input.eof())
        return false;
    color = sf::Color(static_cast<std::uint8_t>(red), static_cast<std::uint8_t>(green),
        static_cast<std::uint8_t>(blue));
    return true;
}

void Panel::UpdateValidationStatus() {
    double parsed = 0.0;
    sf::Color parsedColor;
    if (!ParseRgb(rgbTextBox.GetValue(), parsedColor)) {
        inputStatusLabel.SetText("RGB must be three values from 0 to 255.");
    } else if (!ParsePositiveNumber(amountTextBox.GetValue(), parsed)) {
        inputStatusLabel.SetText("Amount must be a positive number.");
    } else if (!ParsePositiveNumber(maxAmountTextBox.GetValue(), parsed)) {
        inputStatusLabel.SetText("Max threshold must be positive.");
    } else if (!ParsePositiveNumber(emitterAmountTextBox.GetValue(), parsed)) {
        inputStatusLabel.SetText("Emitter amount must be positive.");
    } else if (!ParsePositiveNumber(emitterIntervalTextBox.GetValue(), parsed)) {
        inputStatusLabel.SetText("Emitter interval must be positive.");
    } else {
        inputStatusLabel.SetText("");
    }
}

void Panel::RemoveSelectedLiquid() {
    if (liquids.size() <= 1)
        return;
    const std::size_t selected = liquidSelector.GetSelectedIndex();
    if (selected < liquids.size())
        liquids.erase(liquids.begin() + static_cast<std::ptrdiff_t>(selected));
    liquidSelector.SetOptions(LiquidNames(liquids));
    LayoutControls();
}
