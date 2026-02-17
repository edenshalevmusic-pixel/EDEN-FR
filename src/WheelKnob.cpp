#include "WheelKnob.h"

WheelKnob::WheelKnob(const juce::String& label) : labelText(label)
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

WheelKnob::~WheelKnob() {}

void WheelKnob::setAttachment(juce::AudioProcessorValueTreeState& apvts,
                               const juce::String& paramID)
{
    attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        apvts, paramID, hiddenSlider);
    value = static_cast<float>(hiddenSlider.getValue());
}

void WheelKnob::setValue(float newValue)
{
    value = juce::jlimit(0.0f, 1.0f, newValue);
    hiddenSlider.setValue(value, juce::sendNotificationSync);
    repaint();
}

void WheelKnob::resized()
{
    hiddenSlider.setBounds(getLocalBounds());
}

void WheelKnob::mouseDown(const juce::MouseEvent& e)
{
    isDragging = true;
    dragStartValue = value;
    dragStartY = e.y;
    setMouseCursor(juce::MouseCursor::NoCursor);
}

void WheelKnob::mouseDrag(const juce::MouseEvent& e)
{
    if (!isDragging) return;

    float sensitivity = 0.005f;
    if (e.mods.isShiftDown()) sensitivity = 0.001f; // Fine control

    float delta = static_cast<float>(dragStartY - e.y) * sensitivity;
    float newValue = juce::jlimit(0.0f, 1.0f, dragStartValue + delta);

    hiddenSlider.setValue(newValue, juce::sendNotificationSync);
}

void WheelKnob::mouseUp(const juce::MouseEvent&)
{
    isDragging = false;
    setMouseCursor(juce::MouseCursor::NormalCursor);
}

void WheelKnob::mouseDoubleClick(const juce::MouseEvent&)
{
    // Reset to default on double-click
    hiddenSlider.setValue(hiddenSlider.getDoubleClickReturnValue(), juce::sendNotificationSync);
}

void WheelKnob::drawSpoke(juce::Graphics& g, float cx, float cy,
                           float innerR, float outerR, float angle, float spokeWidth)
{
    float cosA = std::cos(angle);
    float sinA = std::sin(angle);
    float x1 = cx + innerR * cosA;
    float y1 = cy + innerR * sinA;
    float x2 = cx + outerR * cosA;
    float y2 = cy + outerR * sinA;

    g.drawLine(x1, y1, x2, y2, spokeWidth);
}

void WheelKnob::drawWheel(juce::Graphics& g, float cx, float cy,
                           float radius, float rotationAngle)
{
    // Tire (outer ring) - dark rubber
    g.setColour(juce::Colour(30, 30, 30));
    g.fillEllipse(cx - radius, cy - radius, radius * 2.0f, radius * 2.0f);

    // Tire tread ring
    g.setColour(juce::Colour(45, 45, 45));
    float treadR = radius * 0.92f;
    g.drawEllipse(cx - treadR, cy - treadR, treadR * 2.0f, treadR * 2.0f, 3.0f);

    // Rim (alloy wheel) - SEAT Leon FR style 5-spoke
    float rimRadius = radius * 0.78f;

    // Rim background - dark gunmetal
    g.setColour(juce::Colour(55, 55, 60));
    g.fillEllipse(cx - rimRadius, cy - rimRadius, rimRadius * 2.0f, rimRadius * 2.0f);

    // Rim edge ring
    g.setColour(juce::Colour(100, 100, 105));
    g.drawEllipse(cx - rimRadius, cy - rimRadius, rimRadius * 2.0f, rimRadius * 2.0f, 2.5f);

    // Inner rim ring
    float innerRimR = rimRadius * 0.35f;
    g.setColour(juce::Colour(70, 70, 75));
    g.fillEllipse(cx - innerRimR, cy - innerRimR, innerRimR * 2.0f, innerRimR * 2.0f);

    // 5 spokes - FR style twin-spoke design
    int numSpokes = 5;
    float spokeInnerR = innerRimR * 0.9f;
    float spokeOuterR = rimRadius * 0.92f;

    for (int i = 0; i < numSpokes; ++i)
    {
        float baseAngle = rotationAngle + (float)i * juce::MathConstants<float>::twoPi / (float)numSpokes;

        // Twin spoke (two lines close together per spoke)
        float offset = 0.08f;
        g.setColour(juce::Colour(140, 140, 148));
        drawSpoke(g, cx, cy, spokeInnerR, spokeOuterR, baseAngle - offset, 4.0f);
        drawSpoke(g, cx, cy, spokeInnerR, spokeOuterR, baseAngle + offset, 4.0f);

        // Spoke highlight
        g.setColour(juce::Colour(180, 180, 188).withAlpha(0.4f));
        drawSpoke(g, cx, cy, spokeInnerR, spokeOuterR, baseAngle - offset + 0.02f, 1.5f);
    }

    // Center cap
    float capR = innerRimR * 0.6f;
    g.setColour(juce::Colour(50, 50, 55));
    g.fillEllipse(cx - capR, cy - capR, capR * 2.0f, capR * 2.0f);

    // Center cap highlight
    g.setColour(juce::Colour(90, 90, 95));
    g.drawEllipse(cx - capR, cy - capR, capR * 2.0f, capR * 2.0f, 1.5f);

    // SEAT logo placeholder - small "S" shape
    g.setColour(juce::Colour(160, 160, 168));
    g.setFont(juce::Font(capR * 0.9f, juce::Font::bold));
    g.drawText("S", juce::Rectangle<float>(cx - capR, cy - capR, capR * 2.0f, capR * 2.0f),
               juce::Justification::centred, false);
}

void WheelKnob::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    float labelHeight = 20.0f;
    auto wheelArea = bounds.removeFromTop(bounds.getHeight() - labelHeight);

    float wheelSize = juce::jmin(wheelArea.getWidth(), wheelArea.getHeight());
    float cx = wheelArea.getCentreX();
    float cy = wheelArea.getCentreY();
    float radius = wheelSize * 0.48f;

    // Rotation angle: 0 to 270 degrees mapped from value 0-1
    float rotationAngle = value * juce::MathConstants<float>::pi * 1.5f;

    drawWheel(g, cx, cy, radius, rotationAngle);

    // Value indicator - small dot on the rim
    float indicatorR = radius * 0.85f;
    float indicatorAngle = -juce::MathConstants<float>::pi * 0.75f + rotationAngle;
    float dotX = cx + indicatorR * std::cos(indicatorAngle);
    float dotY = cy + indicatorR * std::sin(indicatorAngle);
    g.setColour(juce::Colour(200, 0, 0)); // FR red
    g.fillEllipse(dotX - 3.0f, dotY - 3.0f, 6.0f, 6.0f);

    // Label
    g.setColour(juce::Colours::white.withAlpha(0.8f));
    g.setFont(juce::Font(13.0f, juce::Font::bold));
    g.drawText(labelText, bounds.removeFromBottom(labelHeight),
               juce::Justification::centred, false);

    // Value text
    int displayVal = static_cast<int>(value * 100.0f);
    g.setFont(juce::Font(11.0f));
    g.setColour(juce::Colours::white.withAlpha(0.5f));
    g.drawText(juce::String(displayVal) + "%",
               juce::Rectangle<float>(cx - 25.0f, cy + radius + 2.0f, 50.0f, 14.0f),
               juce::Justification::centred, false);
}
