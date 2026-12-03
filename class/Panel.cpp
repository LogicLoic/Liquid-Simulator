#include "Panel.hpp"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <iomanip>
#include <sstream>
#include <stdexcept>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <commdlg.h>
#endif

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

std::vector<std::string> BrushShapeNames(bool includeCustom) {
    std::vector<std::string> names{"Circle", "Square", "Triangle", "Diamond", "Cross"};
    if (includeCustom)
        names.push_back("Custom");
    return names;
}

std::string ColorToHex(sf::Color color) {
    const char* digits = "0123456789ABCDEF";
    std::string value = "#000000";
    const std::uint8_t channels[] = {color.r, color.g, color.b};
    for (std::size_t i = 0; i < 3; ++i) {
        value[1 + i * 2] = digits[channels[i] >> 4];
        value[2 + i * 2] = digits[channels[i] & 0x0F];
    }
    return value;
}

bool ParseColorValue(const std::string& value, sf::Color& color) {
    if (!value.empty() && (value[0] == '#' ||
        (value.size() > 1 && value[0] == '0' && (value[1] == 'x' || value[1] == 'X')))) {
        const std::size_t start = value[0] == '#' ? 1 : 2;
        if (value.size() - start != 6)
            return false;
        unsigned int channels[3] = {};
        for (std::size_t i = 0; i < 3; ++i) {
            const std::size_t offset = start + i * 2;
            for (std::size_t digit = 0; digit < 2; ++digit) {
                const char character = value[offset + digit];
                unsigned int nibble = 0;
                if (character >= '0' && character <= '9')
                    nibble = static_cast<unsigned int>(character - '0');
                else if (character >= 'a' && character <= 'f')
                    nibble = static_cast<unsigned int>(character - 'a' + 10);
                else if (character >= 'A' && character <= 'F')
                    nibble = static_cast<unsigned int>(character - 'A' + 10);
                else
                    return false;
                channels[i] = (channels[i] << 4) | nibble;
            }
        }
        color = sf::Color(static_cast<std::uint8_t>(channels[0]),
            static_cast<std::uint8_t>(channels[1]), static_cast<std::uint8_t>(channels[2]));
        return true;
    }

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
}

Panel::Panel()
    : font(LoadPanelFont()),
      liquids{{"Liquid 1", sf::Color(0, 255, 255)}},
      title("LIQUID SIMULATOR"),
      inputStatusLabel(),
      liquidSelector("Liquid", LiquidNames(liquids)),
      addLiquidButton("Add type"),
      removeLiquidButton("Remove type"),
      colorButton("Choose color: #00FFFF"),
      toolModes({"Create liquid", "Remove liquid", "Create wall", "Create emitter"}),
      amountTextBox("Amount", "100"),
      brushSize("Brush size", 5, 1, 50),
      brushShape("Brush shape", BrushShapeNames(false)),
      drawCustomBrushButton("Draw custom brush"),
      speed({"Extremely slow", "Slow", "Normal", "Fast", "Extremely fast"}, 2),
      playButton("Play"),
      stopButton("Stop"),
      stepButton("Step"),
      directionalBlendSlider("Flow blend", 100, 0, 100, "%"),
      pixelAmountLabel("Pixel under cursor: 0"),
      zoomSlider("Zoom", 4, 2, 16),
      zoomPreviewLabel("Zoomed cursor view"),
      liquidTotalsLabel("Liquid totals:"),
      clearAllButton("Clear all"),
      clearSelectedButton("Clear selected"),
      clearEmittersButton("Clear emitters"),
      saveButton("Save"),
      loadButton("Load"),
      imageColorLimit("Image colors", 16, 1, 16),
      loadImageButton("Load image"),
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

void Panel::Draw(sf::RenderWindow& window, const sf::Texture& mapTexture,
    sf::Vector2i previewCenter) {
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
    if (liquidSelector.IsExpanded()) {
        brushShape.Draw(window, font);
        liquidSelector.Draw(window, font);
    } else {
        liquidSelector.Draw(window, font);
        brushShape.Draw(window, font);
    }
    DrawZoomPreview(window, mapTexture, previewCenter);
    window.setView(previousView);
}

void Panel::DrawZoomPreview(sf::RenderWindow& window, const sf::Texture& mapTexture,
    sf::Vector2i previewCenter) const {
    sf::RectangleShape background(zoomPreviewSize);
    background.setPosition(zoomPreviewPosition);
    background.setFillColor(sf::Color(18, 18, 18));
    window.draw(background);

    const sf::Vector2u textureSize = mapTexture.getSize();
    if (textureSize.x == 0 || textureSize.y == 0)
        return;

    constexpr float padding = 2.0f;
    const sf::Vector2f imagePosition = zoomPreviewPosition + sf::Vector2f(padding, padding);
    const sf::Vector2f imageSize(
        std::max(1.0f, zoomPreviewSize.x - padding * 2.0f),
        std::max(1.0f, zoomPreviewSize.y - padding * 2.0f));
    const int textureWidth = static_cast<int>(textureSize.x);
    const int textureHeight = static_cast<int>(textureSize.y);
    const int sourceWidth = std::min(textureWidth, std::max(1,
        static_cast<int>(imageSize.x / static_cast<float>(zoomSlider.GetValue()))));
    const int sourceHeight = std::min(textureHeight, std::max(1,
        static_cast<int>(imageSize.y / static_cast<float>(zoomSlider.GetValue()))));
    const int cursorX = std::clamp(previewCenter.x, 0, textureWidth - 1);
    const int cursorY = std::clamp(previewCenter.y, 0, textureHeight - 1);
    const int sourceLeft = std::clamp(cursorX - sourceWidth / 2, 0, textureWidth - sourceWidth);
    const int sourceTop = std::clamp(cursorY - sourceHeight / 2, 0, textureHeight - sourceHeight);

    sf::Sprite preview(mapTexture);
    preview.setTextureRect(sf::IntRect(
        {sourceLeft, sourceTop}, {sourceWidth, sourceHeight}));
    preview.setPosition(imagePosition);
    const sf::Vector2f pixelSize(imageSize.x / static_cast<float>(sourceWidth),
        imageSize.y / static_cast<float>(sourceHeight));
    preview.setScale(pixelSize);
    window.draw(preview);

    sf::RectangleShape cursorMarker(pixelSize);
    cursorMarker.setPosition({
        imagePosition.x + static_cast<float>(cursorX - sourceLeft) * pixelSize.x,
        imagePosition.y + static_cast<float>(cursorY - sourceTop) * pixelSize.y
    });
    cursorMarker.setFillColor(sf::Color::Transparent);
    cursorMarker.setOutlineColor(sf::Color(255, 80, 80));
    cursorMarker.setOutlineThickness(1.0f);
    window.draw(cursorMarker);

    sf::RectangleShape border(zoomPreviewSize);
    border.setPosition(zoomPreviewPosition);
    border.setFillColor(sf::Color::Transparent);
    border.setOutlineColor(sf::Color(130, 130, 130));
    border.setOutlineThickness(1.0f);
    window.draw(border);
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
    bool comboHandled = false;
    if (liquidSelector.IsExpanded())
        comboHandled = liquidSelector.HandleEvent(event, panelMouse) ||
            brushShape.HandleEvent(event, panelMouse);
    else if (brushShape.IsExpanded())
        comboHandled = brushShape.HandleEvent(event, panelMouse) ||
            liquidSelector.HandleEvent(event, panelMouse);
    else
        comboHandled = liquidSelector.HandleEvent(event, panelMouse) ||
            brushShape.HandleEvent(event, panelMouse);

    if (comboHandled) {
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
    if (drawCustomBrushButton.HandleEvent(event, panelMouse))
        ShowCustomBrushPrompt();
    if (colorButton.HandleEvent(event, panelMouse)) {
        sf::Color chosenColor = selectedColor;
        if (ShowColorPrompt(chosenColor)) {
            selectedColor = chosenColor;
            std::ostringstream label;
            label << "Choose color: " << ColorToHex(selectedColor);
            colorButton.SetText(label.str());
        }
    }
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
    if (saveButton.HandleEvent(event, panelMouse))
        saveRequested = true;
    if (loadButton.HandleEvent(event, panelMouse))
        loadRequested = true;
    if (loadImageButton.HandleEvent(event, panelMouse))
        imageLoadRequested = true;

    UpdateValidationStatus();
    return handled || IsInside(mousePosition.x);
}

bool Panel::IsInside(int x) const {
    return x >= xOffset;
}

BrushType Panel::GetToolMode() const {
    switch (toolModes.GetSelectedIndex()) {
    case 1: return BrushType::Erase;
    case 2: return BrushType::Wall;
    case 3: return BrushType::Emitter;
    default: return BrushType::Liquid;
    }
}

sf::Color Panel::GetSelectedLiquidColor() const {
    const std::size_t selected = liquidSelector.GetSelectedIndex();
    return selected < liquids.size() ? liquids[selected].color : sf::Color::Transparent;
}

const std::vector<LiquidDefinition>& Panel::GetLiquids() const {
    return liquids;
}

std::size_t Panel::GetSelectedLiquidIndex() const {
    return liquidSelector.GetSelectedIndex();
}

void Panel::SetLiquids(std::vector<LiquidDefinition> definitions, std::size_t selectedIndex) {
    liquids = std::move(definitions);
    liquidSelector.SetOptions(LiquidNames(liquids));
    liquidSelector.SetSelectedIndex(selectedIndex);
    liquidAmountLabels.clear();
    LayoutControls();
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

BrushShape Panel::GetBrushShape() const {
    switch (brushShape.GetSelectedIndex()) {
    case 1: return BrushShape::Square;
    case 2: return BrushShape::Triangle;
    case 3: return BrushShape::Diamond;
    case 4: return BrushShape::Cross;
    case 5: return BrushShape::Custom;
    default: return BrushShape::Circle;
    }
}

const std::vector<std::uint8_t>& Panel::GetCustomBrushPattern() const {
    return customBrushPattern;
}

double Panel::GetSpeedMultiplier() const {
    switch (speed.GetSelectedIndex()) {
    case 0: return 1.0 / 16.0;
    case 1: return 1.0 / 4.0;
    case 3: return 4.0;
    case 4: return 16.0;
    default: return 1.0;
    }
}

double Panel::GetDirectionalBlend() const {
    return static_cast<double>(directionalBlendSlider.GetValue()) / 100.0;
}

bool Panel::IsPlaying() const {
    return playing;
}

void Panel::SetPlaying(bool value) {
    playing = value;
}

double Panel::GetMaxRenderingAmount() const {
    double value = 0.0;
    return ParsePositiveNumber(maxAmountTextBox.GetValue(), value) ? value : 1000.0;
}

int Panel::GetImageColorLimit() const {
    return imageColorLimit.GetValue();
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

bool Panel::ConsumeSaveRequest() {
    const bool requested = saveRequested;
    saveRequested = false;
    return requested;
}

bool Panel::ConsumeLoadRequest() {
    const bool requested = loadRequested;
    loadRequested = false;
    return requested;
}

bool Panel::ConsumeImageLoadRequest() {
    const bool requested = imageLoadRequested;
    imageLoadRequested = false;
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

    colorButton.SetPosition({left, y});
    colorButton.SetSize({controlWidth, 22.0f});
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

    drawCustomBrushButton.SetPosition({left, y});
    drawCustomBrushButton.SetSize({controlWidth, 22.0f});
    y += 22.0f + gap;

    speed.SetPosition({left, y});
    speed.SetSize({controlWidth, 17.0f * 5.0f});
    y += 17.0f * 5.0f + gap;

    playButton.SetPosition({left, y});
    const float thirdWidth = (controlWidth - 8.0f) / 3.0f;
    playButton.SetSize({thirdWidth, 22.0f});
    stopButton.SetPosition({left + thirdWidth + 4.0f, y});
    stopButton.SetSize({thirdWidth, 22.0f});
    stepButton.SetPosition({left + (thirdWidth + 4.0f) * 2.0f, y});
    stepButton.SetSize({thirdWidth, 22.0f});
    y += 25.0f;

    directionalBlendSlider.SetPosition({left, y});
    directionalBlendSlider.SetSize({controlWidth, 32.0f});
    y += 35.0f;

    pixelAmountLabel.SetPosition({left, y});
    pixelAmountLabel.SetSize({controlWidth, 17.0f});
    y += 19.0f;

    zoomSlider.SetPosition({left, y});
    zoomSlider.SetSize({controlWidth, 32.0f});
    y += 35.0f;

    zoomPreviewLabel.SetPosition({left, y});
    zoomPreviewLabel.SetSize({controlWidth, 17.0f});
    y += 19.0f;

    zoomPreviewPosition = {left, y};
    zoomPreviewSize = {controlWidth, 112.0f};
    y += zoomPreviewSize.y + gap;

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

    saveButton.SetPosition({left, y});
    saveButton.SetSize({halfWidth, 22.0f});
    loadButton.SetPosition({left + halfWidth + 4.0f, y});
    loadButton.SetSize({halfWidth, 22.0f});
    y += 22.0f + gap;

    imageColorLimit.SetPosition({left, y});
    imageColorLimit.SetSize({controlWidth, 22.0f});
    y += 22.0f + gap;

    loadImageButton.SetPosition({left, y});
    loadImageButton.SetSize({controlWidth, 22.0f});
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
        &title, &inputStatusLabel, &liquidSelector, &addLiquidButton, &removeLiquidButton, &colorButton,
        &toolModes, &amountTextBox, &brushSize, &brushShape, &drawCustomBrushButton, &speed,
        &playButton, &stopButton, &stepButton, &directionalBlendSlider,
        &pixelAmountLabel, &zoomSlider,
        &zoomPreviewLabel, &liquidTotalsLabel,
        &clearAllButton, &clearSelectedButton, &clearEmittersButton, &saveButton, &loadButton,
        &imageColorLimit, &loadImageButton,
        &maxAmountTextBox,
        &emitterAmountTextBox, &emitterIntervalTextBox, &emitterAdditional
    };
    for (Label& label : liquidAmountLabels)
        controls.push_back(&label);
    return controls;
}

void Panel::AddLiquidFromInput() {
    const sf::Color color = selectedColor;

    std::ostringstream option;
    option << "Liquid " << liquids.size() + 1 << " ("
        << static_cast<int>(color.r) << ',' << static_cast<int>(color.g) << ','
        << static_cast<int>(color.b) << ')';
    liquids.push_back({option.str(), color});
    liquidSelector.SetOptions(LiquidNames(liquids));
    liquidSelector.SetSelectedIndex(liquids.size() - 1);
    LayoutControls();
}

bool Panel::ShowCustomBrushPrompt() {
    constexpr int gridSize = static_cast<int>(Brush::CustomPatternSize);
    constexpr float cellSize = 24.0f;
    constexpr float gridX = 58.0f;
    constexpr float gridY = 44.0f;

    sf::RenderWindow prompt(sf::VideoMode({500, 490}), "Draw custom brush",
        sf::State::Windowed);
    prompt.setFramerateLimit(30);

    std::vector<std::uint8_t> workingPattern = customBrushPattern;
    Label instruction("Left click/drag to draw; right click/drag to erase.");
    instruction.SetPosition({16.0f, 12.0f});
    instruction.SetSize({468.0f, 18.0f});

    Button clearButton("Clear");
    clearButton.SetPosition({58.0f, 450.0f});
    clearButton.SetSize({76.0f, 24.0f});

    Button cancelButton("Cancel");
    cancelButton.SetPosition({336.0f, 450.0f});
    cancelButton.SetSize({72.0f, 24.0f});

    Button applyButton("Use brush");
    applyButton.SetPosition({418.0f, 450.0f});
    applyButton.SetSize({74.0f, 24.0f});

    Label status;
    status.SetPosition({58.0f, 430.0f});
    status.SetSize({384.0f, 16.0f});
    status.SetColor(sf::Color(255, 155, 125));

    const auto isInsideGrid = [](sf::Vector2i position) {
        return position.x >= static_cast<int>(gridX) &&
            position.x < static_cast<int>(gridX + gridSize * cellSize) &&
            position.y >= static_cast<int>(gridY) &&
            position.y < static_cast<int>(gridY + gridSize * cellSize);
    };
    const auto paintCell = [&](sf::Vector2i position, bool filled) {
        if (!isInsideGrid(position))
            return;
        const int column = static_cast<int>(
            (static_cast<float>(position.x) - gridX) / cellSize);
        const int row = static_cast<int>(
            (static_cast<float>(position.y) - gridY) / cellSize);
        const std::size_t index = static_cast<std::size_t>(row * gridSize + column);
        workingPattern[index] = filled ? 1 : 0;
    };

    bool accepted = false;
    bool drawing = false;
    sf::Mouse::Button drawingButton = sf::Mouse::Button::Left;
    while (prompt.isOpen()) {
        while (const auto event = prompt.pollEvent()) {
            if (event->is<sf::Event::Closed>()) {
                prompt.close();
                break;
            }

            if (const auto* pressed = event->getIf<sf::Event::MouseButtonPressed>()) {
                if (pressed->button == sf::Mouse::Button::Left ||
                    pressed->button == sf::Mouse::Button::Right) {
                    drawing = isInsideGrid(pressed->position);
                    drawingButton = pressed->button;
                    if (drawing)
                        paintCell(pressed->position,
                            drawingButton == sf::Mouse::Button::Left);
                }

                if (pressed->button == sf::Mouse::Button::Left) {
                    const sf::Vector2f position(static_cast<float>(pressed->position.x),
                        static_cast<float>(pressed->position.y));
                    if (clearButton.HandleEvent(*event, position)) {
                        std::fill(workingPattern.begin(), workingPattern.end(), 0);
                        status.SetText("");
                        drawing = false;
                    } else if (cancelButton.HandleEvent(*event, position)) {
                        prompt.close();
                        break;
                    } else if (applyButton.HandleEvent(*event, position)) {
                        if (std::any_of(workingPattern.begin(), workingPattern.end(),
                                [](std::uint8_t cell) { return cell != 0; })) {
                            customBrushPattern = std::move(workingPattern);
                            brushShape.SetOptions(BrushShapeNames(true));
                            brushShape.SetSelectedIndex(5);
                            accepted = true;
                            prompt.close();
                            break;
                        }
                        status.SetText("Draw at least one cell before using the brush.");
                    }
                }
            }

            if (const auto* released = event->getIf<sf::Event::MouseButtonReleased>()) {
                if (released->button == drawingButton)
                    drawing = false;
            }

            if (drawing) {
                if (const auto* moved = event->getIf<sf::Event::MouseMoved>())
                    paintCell(moved->position,
                        drawingButton == sf::Mouse::Button::Left);
            }
        }

        if (!prompt.isOpen())
            break;
        prompt.clear(sf::Color(50, 50, 50));
        instruction.Draw(prompt, font);

        sf::RectangleShape gridBackground(
            {cellSize * gridSize, cellSize * gridSize});
        gridBackground.setPosition({gridX, gridY});
        gridBackground.setFillColor(sf::Color(25, 25, 25));
        prompt.draw(gridBackground);
        for (int row = 0; row < gridSize; ++row) {
            for (int column = 0; column < gridSize; ++column) {
                const std::size_t index =
                    static_cast<std::size_t>(row * gridSize + column);
                sf::RectangleShape cell({cellSize - 1.0f, cellSize - 1.0f});
                cell.setPosition({gridX + column * cellSize, gridY + row * cellSize});
                cell.setFillColor(workingPattern[index]
                    ? sf::Color(100, 185, 215) : sf::Color(55, 55, 55));
                prompt.draw(cell);
            }
        }

        clearButton.Draw(prompt, font);
        cancelButton.Draw(prompt, font);
        applyButton.Draw(prompt, font);
        status.Draw(prompt, font);
        prompt.display();
    }

    return accepted;
}

bool Panel::ShowColorPrompt(sf::Color& color) {
    sf::RenderWindow prompt(sf::VideoMode({420, 190}), "Choose liquid color",
        sf::State::Windowed);
    prompt.setFramerateLimit(30);

    Label instruction("Enter R,G,B (0-255) or #RRGGBB / 0xRRGGBB:");
    instruction.SetPosition({16.0f, 12.0f});
    instruction.SetSize({388.0f, 18.0f});

    TextBox colorInput("Color", ColorToHex(color));
    colorInput.SetPosition({16.0f, 36.0f});
    colorInput.SetSize({388.0f, 24.0f});

    Button windowsPalette("Windows palette...");
    windowsPalette.SetPosition({16.0f, 72.0f});
    windowsPalette.SetSize({150.0f, 24.0f});

    Button cancelButton("Cancel");
    cancelButton.SetPosition({246.0f, 148.0f});
    cancelButton.SetSize({72.0f, 24.0f});

    Button applyButton("Apply");
    applyButton.SetPosition({328.0f, 148.0f});
    applyButton.SetSize({76.0f, 24.0f});

    Label status;
    status.SetPosition({16.0f, 112.0f});
    status.SetSize({388.0f, 18.0f});
    status.SetColor(sf::Color(255, 155, 125));

    sf::RectangleShape preview({238.0f, 24.0f});
    preview.setPosition({178.0f, 72.0f});
    preview.setOutlineColor(sf::Color(150, 150, 150));
    preview.setOutlineThickness(1.0f);
    preview.setFillColor(color);

    bool accepted = false;
    while (prompt.isOpen()) {
        while (const auto event = prompt.pollEvent()) {
            if (event->is<sf::Event::Closed>()) {
                prompt.close();
                break;
            }

            const sf::Vector2i mousePosition = sf::Mouse::getPosition(prompt);
            colorInput.HandleEvent(*event,
                {static_cast<float>(mousePosition.x), static_cast<float>(mousePosition.y)});

            if (windowsPalette.HandleEvent(*event,
                {static_cast<float>(mousePosition.x), static_cast<float>(mousePosition.y)})) {
#ifdef _WIN32
                static COLORREF customColors[16] = {};
                CHOOSECOLORA chooser{};
                chooser.lStructSize = sizeof(chooser);
                chooser.hwndOwner = prompt.getNativeHandle();
                chooser.rgbResult = RGB(color.r, color.g, color.b);
                chooser.lpCustColors = customColors;
                chooser.Flags = CC_FULLOPEN | CC_RGBINIT;
                if (ChooseColorA(&chooser)) {
                    color = sf::Color(GetRValue(chooser.rgbResult),
                        GetGValue(chooser.rgbResult), GetBValue(chooser.rgbResult));
                    colorInput.SetValue(ColorToHex(color));
                    preview.setFillColor(color);
                }
#else
                status.SetText("The Windows color palette is only available on Windows.");
#endif
            }

            const sf::Vector2f position(static_cast<float>(mousePosition.x),
                static_cast<float>(mousePosition.y));
            if (cancelButton.HandleEvent(*event, position)) {
                prompt.close();
                break;
            }
            if (applyButton.HandleEvent(*event, position)) {
                sf::Color parsedColor;
                if (ParseColorValue(colorInput.GetValue(), parsedColor)) {
                    color = parsedColor;
                    accepted = true;
                    prompt.close();
                    break;
                }
                status.SetText("Use decimal R,G,B or a 6-digit hexadecimal value.");
            }
        }

        if (!prompt.isOpen())
            break;
        prompt.clear(sf::Color(50, 50, 50));
        instruction.Draw(prompt, font);
        colorInput.Draw(prompt, font);
        windowsPalette.Draw(prompt, font);
        cancelButton.Draw(prompt, font);
        applyButton.Draw(prompt, font);
        status.Draw(prompt, font);
        prompt.draw(preview);
        prompt.display();
    }
    return accepted;
}

void Panel::UpdateValidationStatus() {
    double parsed = 0.0;
    if (!ParsePositiveNumber(amountTextBox.GetValue(), parsed)) {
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
