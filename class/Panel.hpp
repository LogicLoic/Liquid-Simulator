#pragma once

#include "Brush.hpp"
#include "GUI/Button.hpp"
#include "GUI/CheckBox.hpp"
#include "GUI/ComboBox.hpp"
#include "GUI/Label.hpp"
#include "GUI/RadioButtonGroup.hpp"
#include "GUI/Slider.hpp"
#include "GUI/SpinBox.hpp"
#include "GUI/TextBox.hpp"
#include <SFML/Graphics.hpp>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

struct LiquidDefinition {
    std::string name;
    sf::Color color;
};

class Panel {
public:
    Panel();
    ~Panel() = default;

    void UpdateLayout(sf::RenderWindow& window);
    void Draw(sf::RenderWindow& window, const sf::Texture& mapTexture,
        sf::Vector2i previewCenter);
    bool HandleEvent(const sf::Event& event, sf::Vector2i mousePosition);
    bool IsInside(int x) const;

    BrushType GetToolMode() const;
    sf::Color GetSelectedLiquidColor() const;
    const std::vector<LiquidDefinition>& GetLiquids() const;
    std::size_t GetSelectedLiquidIndex() const;
    void SetLiquids(std::vector<LiquidDefinition> liquids, std::size_t selectedIndex);
    double GetBrushAmount() const;
    int GetBrushSize() const;
    BrushShape GetBrushShape() const;
    const std::vector<std::uint8_t>& GetCustomBrushPattern() const;
    double GetSpeedMultiplier() const;
    double GetDirectionalBlend() const;
    bool IsPlaying() const;
    void SetPlaying(bool playing);
    double GetMaxRenderingAmount() const;
    int GetImageColorLimit() const;
    double GetEmitterAmount() const;
    double GetEmitterInterval() const;
    bool IsEmitterAdditional() const;
    bool ConsumeClearAll();
    bool ConsumeClearSelected();
    bool ConsumeClearEmitters();
    bool ConsumeFrameAdvance();
    bool ConsumeSaveRequest();
    bool ConsumeLoadRequest();
    bool ConsumeImageLoadRequest();
    void SetPixelAmount(double amount, bool isWall, sf::Color color);
    void SetLiquidTotals(const std::vector<LiquidDefinition>& definitions,
        const std::vector<double>& totals);

private:
    void LayoutControls();
    void DrawZoomPreview(sf::RenderWindow& window, const sf::Texture& mapTexture,
        sf::Vector2i previewCenter) const;
    std::vector<GUIObject*> GetControls();
    void AddLiquidFromInput();
    void RemoveSelectedLiquid();
    void UpdateValidationStatus();
    bool ShowColorPrompt(sf::Color& color);
    bool ShowCustomBrushPrompt();
    static bool ParsePositiveNumber(const std::string& value, double& result);

    sf::Font font;
    sf::RectangleShape background;
    float width = 0.0f;
    float height = 0.0f;
    float xOffset = 0.0f;
    float scrollOffset = 0.0f;
    float contentHeight = 0.0f;
    sf::Vector2f zoomPreviewPosition;
    sf::Vector2f zoomPreviewSize;
    bool playing = true;
    bool clearAllRequested = false;
    bool clearSelectedRequested = false;
    bool clearEmittersRequested = false;
    bool frameAdvanceRequested = false;
    bool saveRequested = false;
    bool loadRequested = false;
    bool imageLoadRequested = false;
    std::vector<LiquidDefinition> liquids;
    std::vector<std::uint8_t> customBrushPattern = std::vector<std::uint8_t>(
        Brush::CustomPatternSize * Brush::CustomPatternSize, 0);

    Label title;
    Label inputStatusLabel;
    ComboBox liquidSelector;
    Button addLiquidButton;
    Button removeLiquidButton;
    Button colorButton;
    sf::Color selectedColor = sf::Color(0, 255, 255);
    RadioButtonGroup toolModes;
    TextBox amountTextBox;
    SpinBox brushSize;
    ComboBox brushShape;
    Button drawCustomBrushButton;
    RadioButtonGroup speed;
    Button playButton;
    Button stopButton;
    Button stepButton;
    Slider directionalBlendSlider;
    Label pixelAmountLabel;
    Slider zoomSlider;
    Label zoomPreviewLabel;
    Label liquidTotalsLabel;
    std::vector<Label> liquidAmountLabels;
    Button clearAllButton;
    Button clearSelectedButton;
    Button clearEmittersButton;
    Button saveButton;
    Button loadButton;
    SpinBox imageColorLimit;
    Button loadImageButton;
    TextBox maxAmountTextBox;
    TextBox emitterAmountTextBox;
    TextBox emitterIntervalTextBox;
    CheckBox emitterAdditional;
};
