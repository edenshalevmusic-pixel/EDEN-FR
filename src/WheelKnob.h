#pragma once
#include <JuceHeader.h>

class WheelKnob : public juce::Component
{
public:
    WheelKnob(const juce::String& label);
    ~WheelKnob() override;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;
    void mouseUp(const juce::MouseEvent& e) override;
    void mouseDoubleClick(const juce::MouseEvent& e) override;

    void setValue(float newValue);
    float getValue() const { return value; }

    void setAttachment(juce::AudioProcessorValueTreeState& apvts,
                       const juce::String& paramID);

private:
    void drawWheel(juce::Graphics& g, float centerX, float centerY,
                   float radius, float rotationAngle);
    void drawSpoke(juce::Graphics& g, float cx, float cy, float innerR,
                   float outerR, float angle, float spokeWidth);

    float value = 0.0f;           // 0.0 to 1.0
    float dragStartValue = 0.0f;
    int dragStartY = 0;
    bool isDragging = false;
    juce::String labelText;

    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    juce::Slider hiddenSlider; // Hidden slider for APVTS attachment

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(WheelKnob)
};
