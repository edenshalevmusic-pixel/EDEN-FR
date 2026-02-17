#include "PhotoWheelKnob.h"

PhotoWheelKnob::PhotoWheelKnob(const juce::String& label) : labelText(label)
{
    hiddenSlider.setRange(0.0, 1.0, 0.001);
    hiddenSlider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    hiddenSlider.setTextBoxStyle(juce::Slider::NoTextBox, true, 0, 0);
    addChildComponent(hiddenSlider);

    hiddenSlider.onValueChange = [this]()
    {
        value = static_cast<float>(hiddenSlider.getValue());
        repaint();
    };
}

PhotoWheelKnob::~PhotoWheelKnob() {}

void PhotoWheelKnob::setWheelImage(const void* data, int dataSize)
{
    wheelImage = juce::ImageCache::getFromMemory(data, dataSize);
}

void PhotoWheelKnob::setAttachment(juce::AudioProcessorValueTreeState& apvts,
                                    const juce::String& paramID)
{
    attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        apvts, paramID, hiddenSlider);
    value = static_cast<float>(hiddenSlider.getValue());
}

void PhotoWheelKnob::resized()
{
    hiddenSlider.setBounds(getLocalBounds());
}

void PhotoWheelKnob::mouseDown(const juce::MouseEvent& e)
{
    isDragging = true;
    dragStartValue = value;
    dragStartY = e.y;
    setMouseCursor(juce::MouseCursor::NoCursor);
}

void PhotoWheelKnob::mouseDrag(const juce::MouseEvent& e)
{
    if (!isDragging) return;

    float sensitivity = 0.005f;
    if (e.mods.isShiftDown()) sensitivity = 0.001f;

    float delta = static_cast<float>(dragStartY - e.y) * sensitivity;
    float newValue = juce::jlimit(0.0f, 1.0f, dragStartValue + delta);

    hiddenSlider.setValue(newValue, juce::sendNotificationSync);
}

void PhotoWheelKnob::mouseUp(const juce::MouseEvent&)
{
    isDragging = false;
    setMouseCursor(juce::MouseCursor::NormalCursor);
}

void PhotoWheelKnob::mouseDoubleClick(const juce::MouseEvent&)
{
    hiddenSlider.setValue(hiddenSlider.getDoubleClickReturnValue(), juce::sendNotificationSync);
}

void PhotoWheelKnob::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    float labelHeight = 20.0f;
    auto wheelArea = bounds.removeFromTop(bounds.getHeight() - labelHeight);

    float wheelSize = juce::jmin(wheelArea.getWidth(), wheelArea.getHeight());
    float cx = wheelArea.getCentreX();
    float cy = wheelArea.getCentreY();
    float radius = wheelSize * 0.5f;

    if (wheelImage.isValid())
    {
        // Rotation: map value 0-1 to 0-270 degrees
        float rotationRadians = value * juce::MathConstants<float>::pi * 1.5f;

        // Save graphics state
        juce::Graphics::ScopedSaveState saveState(g);

        // Set up rotation transform around the wheel center
        juce::AffineTransform transform = juce::AffineTransform::rotation(
            rotationRadians, cx, cy);
        g.addTransform(transform);

        // Draw the wheel image centered at (cx, cy)
        g.drawImage(wheelImage,
                    cx - radius, cy - radius, radius * 2.0f, radius * 2.0f,
                    0, 0, wheelImage.getWidth(), wheelImage.getHeight());
    }

    // Label below the wheel
    g.setColour(juce::Colours::white.withAlpha(0.8f));
    g.setFont(juce::Font(13.0f, juce::Font::bold));
    g.drawText(labelText, bounds.removeFromBottom(labelHeight),
               juce::Justification::centred, false);

    // Value percentage
    int displayVal = static_cast<int>(value * 100.0f);
    g.setFont(juce::Font(11.0f));
    g.setColour(juce::Colours::white.withAlpha(0.5f));
    g.drawText(juce::String(displayVal) + "%",
               juce::Rectangle<float>(cx - 25.0f, cy + radius + 2.0f, 50.0f, 14.0f),
               juce::Justification::centred, false);
}
