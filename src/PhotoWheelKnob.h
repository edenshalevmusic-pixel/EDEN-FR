#pragma once
#include <JuceHeader.h>

class PhotoWheelKnob : public juce::Component
{
public:
    PhotoWheelKnob(const juce::String& label);
    ~PhotoWheelKnob() override;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;
    void mouseUp(const juce::MouseEvent& e) override;
    void mouseDoubleClick(const juce::MouseEvent& e) override;

    void setWheelImage(const void* data, int dataSize);
    void setAttachment(juce::AudioProcessorValueTreeState& apvts,
                       const juce::String& paramID);

    float getValue() const { return value; }

private:
    juce::Image wheelImage;
    float value = 0.0f;
    float dragStartValue = 0.0f;
    int dragStartY = 0;
    bool isDragging = false;
    juce::String labelText;

    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    juce::Slider hiddenSlider;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PhotoWheelKnob)
};
