#pragma once
#include <JuceHeader.h>

class GearboxPanel : public juce::Component, public juce::Timer
{
public:
    GearboxPanel();
    ~GearboxPanel() override;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void mouseDown(const juce::MouseEvent& e) override;
    void mouseUp(const juce::MouseEvent& e) override;
    void mouseExit(const juce::MouseEvent& e) override;
    bool keyPressed(const juce::KeyPress& key) override;
    void timerCallback() override;

    void show();
    void hide();
    bool isShowing() const { return visible; }

    void setGearChangedCallback(std::function<void(int)> cb) { onGearChanged = std::move(cb); }
    void setCurrentGear(int gear) { currentGear = juce::jlimit(1, 9, gear); repaint(); }
    int getCurrentGear() const { return currentGear; }

private:
    struct GearPosition
    {
        int gear;
        float x, y; // Relative position in H-pattern (0-1)
        juce::String label;
    };

    void drawGearboxConsole(juce::Graphics& g, juce::Rectangle<float> area);
    void drawHPattern(juce::Graphics& g, juce::Rectangle<float> area);
    void drawGearKnob(juce::Graphics& g, float x, float y, float size);
    int getGearAtPosition(float x, float y, juce::Rectangle<float> patternArea);

    std::vector<GearPosition> gearPositions;
    int currentGear = 1;
    int hoveredGear = -1;
    bool visible = false;
    float animationProgress = 0.0f; // 0 = hidden, 1 = fully shown

    std::function<void(int)> onGearChanged;

    // Gear names for display
    const juce::String gearNames[9] = {
        "SOFT CLIP", "HARD CLIP", "TUBE",
        "FUZZ", "BITCRUSH", "RECTIFIER",
        "FLANGER", "PHASER", "REVERB"
    };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(GearboxPanel)
};
